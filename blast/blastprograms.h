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


#ifndef BLASTPROGRAMS_H
#define BLASTPROGRAMS_H

#include <QStringList>
#include <atomic>

class BlastQueries;
class QProcess;

//A snapshot of the executable paths. Workers run exactly what was found,
//even if PATH changes between checking the tools and starting a thread.
struct BlastPrograms
{
    explicit BlastPrograms(const QString &directory = {});

    QString makeblastdb;
    QString blastn;
    QString tblastn;

    void findMissing(const QStringList &paths);
    void checkStandardLocations();
    QString missingSearchTool(BlastQueries &queries) const;
    static QString run(QProcess &process, const QString &path, const QStringList &arguments,
                       const std::atomic<bool> &cancelled);
};

#endif // BLASTPROGRAMS_H
