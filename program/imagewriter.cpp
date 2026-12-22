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


#include "imagewriter.h"
#include "batchedsvggenerator.h"
#include <QFileInfo>
#include <QImageWriter>
#include <QPainter>
#include <QSaveFile>

// QSaveFile can report a short write without setting an error. Record
// it here so all image formats report the reason and discard the file.
class ImageSaveFile : public QSaveFile
{
public:
    using QSaveFile::QSaveFile;

protected:
    qint64 writeData(const char * data, qint64 length) override
    {
        const qint64 written = QSaveFile::writeData(data, length);
        if (written >= 0 && written < length)
        {
            cancelWriting();
            setErrorString("Only part of the image could be written. Check the available disk space.");
        }
        return written;
    }
};

QString writeGraphImage(const QString & filename, const QSize & size, bool svg, bool transparent,
                        const std::function<void(QPainter *)> & render)
{
    ImageSaveFile file(filename);
    // Check the actual byte count in writeData, before any buffered flush.
    if (!file.open(QIODevice::WriteOnly | QIODevice::Unbuffered))
        return file.errorString();

    auto paint = [&](QPaintDevice * device)
    {
        QPainter painter;
        if (!painter.begin(device))
            return false;
        if (!transparent)
            painter.fillRect(QRect(QPoint(), size), Qt::white);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::TextAntialiasing);
        render(&painter);
        return painter.end();
    };

    if (svg)
    {
        BatchedSvgGenerator generator;
        generator.setOutputDevice(&file);
        generator.setSize(size);
        generator.setViewBox(QRect(QPoint(), size));
        if (!paint(&generator))
            return file.error() == QFileDevice::NoError ? "Could not render the SVG image." : file.errorString();
    }
    else
    {
        const QByteArray format = QFileInfo(filename).suffix().toLower().toLatin1();
        if (transparent && format != "png")
            return "Please use a .png filename for a transparent PNG.";

        QImage image(size, QImage::Format_ARGB32);
        if (image.isNull())
            return "Could not create an image of this size.";
        if (transparent)
            image.fill(Qt::transparent);
        if (!paint(&image))
            return "Could not render the image.";

        QImageWriter writer(&file, format);
        if (!writer.write(image))
            return file.error() == QFileDevice::NoError ? writer.errorString() : file.errorString();
    }

    if (file.error() != QFileDevice::NoError || !file.commit())
        return file.errorString();
    return QString();
}
