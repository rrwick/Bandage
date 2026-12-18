//Copyright 2026 Ryan Wick

//This file is part of Bandage

//Bandage is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//Bandage is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

//You should have received a copy of the GNU General Public License
//along with Bandage.  If not, see <http://www.gnu.org/licenses/>.


#include "batchedsvggenerator.h"
#include <QBuffer>
#include <QPaintEngine>
#include <QPainterPath>

namespace
{
// QSvgGenerator keeps the entire drawing in memory until QPainter::end().
// Forward one sequence of paint commands to a series of small generators.
// Qt's SVG Tiny generator emits a complete group for each state update,
// so we can split between groups without replaying the scene or its state.
class BatchEngine final : public QPaintEngine
{
public:
    // Match the features advertised by Qt's SVG paint engine.
    BatchEngine() :
        QPaintEngine(PaintEngineFeatures(AllFeatures & ~PerspectiveTransform &
                                        ~ConicalGradientFill & ~PorterDuff))
    {}

    Type type() const override {return SVG;}
    bool begin(QPaintDevice * device) override;
    bool end() override;
    void updateState(const QPaintEngineState & newState) override;
    void drawPath(const QPainterPath & path) override;
    void drawRects(const QRectF * rects, int count) override;
    void drawPixmap(const QRectF &, const QPixmap &, const QRectF &) override {m_failed = true;}

private:
    bool startBatch();
    bool finishBatch(bool last);
    void configure(QSvgGenerator & generator, QBuffer & buffer) const;
    bool getHeader();

    QSvgGenerator * m_output = nullptr;
    QBuffer m_buffer;
    std::unique_ptr<QSvgGenerator> m_batch;
    QPainter m_painter;
    QByteArray m_header;
    qint64 m_estimatedBytes = 0;
    bool m_failed = false;
};

bool BatchEngine::begin(QPaintDevice * device)
{
    m_output = static_cast<QSvgGenerator *>(device);
    if (!m_output->outputDevice() || !m_output->outputDevice()->isWritable())
        return false;
    m_failed = false;
    m_header.clear();
    return startBatch();
}

void BatchEngine::configure(QSvgGenerator & generator, QBuffer & buffer) const
{
    generator.setSize(m_output->size());
    generator.setViewBox(m_output->viewBox());
    generator.setOutputDevice(&buffer);
}

bool BatchEngine::startBatch()
{
    m_estimatedBytes = 0;
    m_buffer.close();
    if (!m_buffer.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    m_batch = std::make_unique<QSvgGenerator>();
    configure(*m_batch, m_buffer);
    return m_painter.begin(m_batch.get());
}

// Only remove the outer group and document tags. Check the wrapper produced
// by this Qt version, including empty definitions. Gradients or other local
// definitions could introduce conflicting IDs or references across batches.
const QByteArray footer = QByteArrayLiteral("</g>\n</svg>\n");

bool BatchEngine::getHeader()
{
    QBuffer empty;
    if (!empty.open(QIODevice::WriteOnly))
        return false;
    QSvgGenerator generator;
    configure(generator, empty);
    QPainter painter;
    if (!painter.begin(&generator) || !painter.end())
        return false;

    m_header = empty.data();
    if (!m_header.contains("<defs>\n</defs>\n<g ") || !m_header.endsWith(">\n\n" + footer))
        return false;
    // Keep one newline at the start of each batch's content. Together with
    // the previous group's closing newline this matches Qt's group separator.
    m_header.chop(footer.size() + 1);
    return true;
}

bool BatchEngine::finishBatch(bool last)
{
    if (!m_painter.end())
        return false;
    m_batch.reset();

    QByteArray & bytes = m_buffer.buffer();
    const bool first = m_header.isEmpty();
    if (!first || !last)
    {
        if (first && !getHeader())
            return false;
        if (!bytes.startsWith(m_header) || !bytes.endsWith(footer))
            return false;
        if (!last)
            bytes.chop(footer.size());
        if (!first)
            bytes.remove(0, m_header.size());
    }

#ifdef Q_OS_WIN
    // Preserve Qt's text-mode output without an unbuffered write per line.
    bytes.replace("\n", "\r\n");
#endif
    return m_output->outputDevice()->write(bytes) == bytes.size();
}

bool BatchEngine::end()
{
    if (!m_failed)
        return finishBatch(true);
    if (m_painter.isActive())
        m_painter.end();
    return false;
}

void BatchEngine::updateState(const QPaintEngineState & newState)
{
    if (m_failed)
        return;

    // Aim for about 1 MiB per batch. A single group can be larger.
    if (m_estimatedBytes >= 1024 * 1024 && (!finishBatch(false) || !startBatch()))
    {
        m_failed = true;
        return;
    }

    // Qt reads the active painter's pen directly for non-scaling strokes.
    m_painter.setPen(newState.pen());
    m_painter.paintEngine()->updateState(newState);
    m_estimatedBytes += 320;
}

void BatchEngine::drawPath(const QPainterPath & path)
{
    if (m_failed)
        return;
    m_painter.paintEngine()->drawPath(path);
    // Count coordinates as well as tags. Label outlines can be very long.
    m_estimatedBytes += 64 + 16LL * path.elementCount();
}

void BatchEngine::drawRects(const QRectF * rects, int count)
{
    if (m_failed)
        return;
    m_painter.paintEngine()->drawRects(rects, count);
    m_estimatedBytes += 64LL * count;
}
}

BatchedSvgGenerator::BatchedSvgGenerator() : m_engine(new BatchEngine) {}
BatchedSvgGenerator::~BatchedSvgGenerator() = default;

QPaintEngine * BatchedSvgGenerator::paintEngine() const
{
    return m_engine.get();
}
