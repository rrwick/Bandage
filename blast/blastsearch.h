//Copyright 2017 Ryan Wick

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


#ifndef BLASTSEARCH_H
#define BLASTSEARCH_H

#include "blasthit.h"
#include "blastqueries.h"
#include <atomic>
#include <vector>
#include <QString>
#include <QList>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QTemporaryDir>
#include "../program/scinot.h"

//This is a class to hold all BLAST search related stuff.
//An instance of it is made available to the whole program
//as a global.

class BlastSearch
{
    // Keep the directory alive until the query files have been closed and removed.
    QScopedPointer<QTemporaryDir> m_tempDirectory;

public:
    BlastQueries m_blastQueries;
    QString m_blastOutput;

    //The GUI sets these to ask a worker in another thread to stop.  Creating a
    //new worker clears them.
    std::atomic<bool> m_cancelBuildBlastDatabase{false};
    std::atomic<bool> m_cancelRunBlastSearch{false};

    QList< QSharedPointer<BlastHit> > m_allHits;

    void clearBlastHits();
    void cleanUp();
    void buildHitsFromBlastOutput();
    void findQueryPaths();
    static QString getNodeNameFromString(QString nodeString);
    bool findProgram(QString programName, QString * command);
    static bool runProgram(QProcess * process, QString command, QStringList arguments,
                           const std::atomic<bool> & cancelled);
    void clearSomeQueries(std::vector<BlastQuery *> queriesToRemove);
    bool createTempDirectory(const QString &parentDirectory);
    QString tempFilePath(const QString &name) const;
    void emptyTempDirectory();
    QString doAutoBlastSearch();
    int loadBlastQueriesFromFastaFile(QString fullFileName);
    QString cleanQueryName(QString queryName);
    void blastQueryChanged(QString queryName);
};

#endif // BLASTSEARCH_H
