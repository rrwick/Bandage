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


#include "buildblastdatabaseworker.h"
#include <QProcess>
#include "../program/globals.h"
#include "../program/settings.h"
#include <QFile>
#include <utility>
#include "../program/textfile.h"
#include "../graph/debruijnnode.h"
#include "../graph/assemblygraph.h"
#include "blastsearch.h"
#include "blastprograms.h"

BuildBlastDatabaseWorker::BuildBlastDatabaseWorker(QString makeblastdbCommand) :
    m_makeblastdbCommand(makeblastdbCommand)
{
    //This is done here, not when the build begins, so the user can cancel
    //before the worker's thread gets going.
    g_blastSearch->m_cancelBuildBlastDatabase = false;
}

void BuildBlastDatabaseWorker::buildBlastDatabase()
{
    // A leftover file from a failed build is not proof of a usable database.
    g_blastSearch->m_databaseReady = false;
    const QString filename = g_blastSearch->tempFilePath("all_nodes.fasta");
    bool hasSequence = false;
    m_error = saveTextFile(filename, [&](QTextStream &out) {
        for (DeBruijnNode *node : std::as_const(g_assemblyGraph->m_deBruijnGraphNodes))
        {
            if (g_blastSearch->m_cancelBuildBlastDatabase)
                return;
            if (!node->sequenceIsMissing())
                hasSequence = true;
            out << node->getFasta(true, false, false);
        }
    });

    if (m_error.isEmpty() && !hasSequence)
        m_error = "Cannot build the BLAST database as this graph contains no sequences";
    if (m_error.isEmpty() && !g_blastSearch->m_cancelBuildBlastDatabase)
    {
        QProcess makeblastdb;
        m_error = BlastPrograms::run(makeblastdb, m_makeblastdbCommand, {"-in", filename, "-dbtype", "nucl"},
                                     g_blastSearch->m_cancelBuildBlastDatabase);
    }
    if (g_blastSearch->m_cancelBuildBlastDatabase)
        m_error = "Build cancelled.";

    if (m_error.isEmpty())
        g_blastSearch->m_databaseReady = true;
    else
        QFile::remove(filename);

    emit finishedBuild(m_error);
}
