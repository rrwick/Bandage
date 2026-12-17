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


#include "runblastsearchworker.h"
#include "../program/globals.h"
#include "../program/settings.h"
#include "blastsearch.h"
#include "../program/memory.h"


RunBlastSearchWorker::RunBlastSearchWorker(QString blastnCommand, QString tblastnCommand, QString parameters) :
    m_blastnCommand(blastnCommand), m_tblastnCommand(tblastnCommand), m_parameters(parameters)
{
    //This is done here, not when the search begins, so the user can cancel
    //before the worker's thread gets going.
    g_blastSearch->m_cancelRunBlastSearch = false;
}


void RunBlastSearchWorker::runBlastSearch()
{
    bool success;

    if (g_blastSearch->m_blastQueries.getQueryCount(NUCLEOTIDE) > 0)
    {
        g_blastSearch->m_blastOutput += runOneBlastSearch(NUCLEOTIDE, &success);
        if (!success)
            return;
    }

    if (g_blastSearch->m_blastQueries.getQueryCount(PROTEIN) > 0 && !g_blastSearch->m_cancelRunBlastSearch)
    {
        g_blastSearch->m_blastOutput += runOneBlastSearch(PROTEIN, &success);
        if (!success)
            return;
    }

    //These can be slow, so they stop early if the user cancels.
    g_blastSearch->buildHitsFromBlastOutput();
    g_blastSearch->findQueryPaths();

    if (g_blastSearch->m_cancelRunBlastSearch)
    {
        //Don't leave incomplete results behind.
        g_blastSearch->clearBlastHits();
        m_error = "BLAST search cancelled.";
        emit finishedSearch(m_error);
        return;
    }

    //If the code got here, then the search completed successfully.
    g_blastSearch->m_blastQueries.searchOccurred();
    m_error = "";
    emit finishedSearch(m_error);
}


QString RunBlastSearchWorker::runOneBlastSearch(SequenceType sequenceType, bool * success)
{
    QString blastCommand;
    QStringList blastCommandArguments = { "-query" };
    if (sequenceType == NUCLEOTIDE) {
        blastCommand = m_blastnCommand;
        blastCommandArguments << g_blastSearch->tempFilePath("nucl_queries.fasta");
    }
    else {
        blastCommand = m_tblastnCommand;
        blastCommandArguments << g_blastSearch->tempFilePath("prot_queries.fasta");
    }
    blastCommandArguments << "-db" << g_blastSearch->tempFilePath("all_nodes.fasta");
    blastCommandArguments << "-outfmt" << "6";
    blastCommandArguments += m_parameters.split(" ", Qt::SkipEmptyParts);

    QProcess blast;
    *success = BlastSearch::runProgram(&blast, blastCommand, blastCommandArguments,
                                       g_blastSearch->m_cancelRunBlastSearch);

    if (!*success)
    {
        if (g_blastSearch->m_cancelRunBlastSearch)
        {
            m_error = "BLAST search cancelled.";
            emit finishedSearch(m_error);
        }
        else
        {
            m_error = "There was a problem running the BLAST search";
            QString stdErr = blast.readAllStandardError();
            if (stdErr.length() > 0)
                m_error += ":\n\n" + stdErr;
            else
                m_error += ".";
            emit finishedSearch(m_error);
        }
        return "";
    }

    return blast.readAllStandardOutput();
}
