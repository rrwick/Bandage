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
#include <QFileInfo>
#include <QImageWriter>
#include <QPainter>
#include <QSaveFile>
#include <QSvgGenerator>

// QSaveFile can report a short write without setting an error. The SVG
// generator doesn't pass that failure back to QPainter, so record it here.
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

QString writeGraphImage(const QString & filename, const QSize & size, bool svg,
                        const std::function<void(QPainter *)> & render)
{
    ImageSaveFile file(filename);
    // Check the actual byte count in writeData, before any buffered flush.
    auto mode = QIODevice::WriteOnly | QIODevice::Unbuffered;
    if (svg)
        mode |= QIODevice::Text;
    if (!file.open(mode))
        return file.errorString();

    auto paint = [&](QPaintDevice * device)
    {
        QPainter painter;
        if (!painter.begin(device))
            return false;
        painter.fillRect(QRect(QPoint(), size), Qt::white);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::TextAntialiasing);
        render(&painter);
        return painter.end();
    };

    if (svg)
    {
        QSvgGenerator generator;
        generator.setOutputDevice(&file);
        generator.setSize(size);
        generator.setViewBox(QRect(QPoint(), size));
        if (!paint(&generator))
            return "Could not render the SVG image.";
    }
    else
    {
        QImage image(size, QImage::Format_ARGB32);
        if (image.isNull())
            return "Could not create an image of this size.";
        if (!paint(&image))
            return "Could not render the image.";

        QImageWriter writer(&file, QFileInfo(filename).suffix().toLower().toLatin1());
        if (!writer.write(image))
            return file.error() == QFileDevice::NoError ? writer.errorString() : file.errorString();
    }

    if (file.error() != QFileDevice::NoError || !file.commit())
        return file.errorString();
    return QString();
}
