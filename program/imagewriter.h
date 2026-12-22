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


#ifndef IMAGEWRITER_H
#define IMAGEWRITER_H

#include <QSize>
#include <QString>
#include <functional>

class QPainter;

// Returns an empty string on success, or the reason the image could not be saved.
QString writeGraphImage(const QString & filename, const QSize & size, bool svg, bool transparent,
                        const std::function<void(QPainter *)> & render);

#endif // IMAGEWRITER_H
