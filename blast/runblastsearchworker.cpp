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
#include "blastsearch.h"
#include "blastprograms.h"


RunBlastSearchWorker::RunBlastSearchWorker(QString blastnCommand, QString tblastnCommand, QString parameters) :
    m_blastnCommand(blastnCommand), m_tblastnCommand(tblastnCommand),
    m_parameters(QProcess::splitCommand(parameters))
{
    // splitCommand accepts an unclosed quote. Triple quotes denote a literal quote.
    if (parameters.remove("\"\"\"").count('"') % 2 != 0)
        m_error = "Unmatched double quote in BLAST parameters.";

    //This is done here, not when the search begins, so the user can cancel
    //before the worker's thread gets going.
    g_blastSearch->m_cancelRunBlastSearch = false;
}


void RunBlastSearchWorker::runBlastSearch()
{
    if (m_error.isEmpty() && !g_blastSearch->m_cancelRunBlastSearch &&
            g_blastSearch->m_blastQueries.getQueryCount(NUCLEOTIDE) > 0)
        runOneBlastSearch(NUCLEOTIDE);

    if (m_error.isEmpty() && !g_blastSearch->m_cancelRunBlastSearch &&
            g_blastSearch->m_blastQueries.getQueryCount(PROTEIN) > 0)
        runOneBlastSearch(PROTEIN);

    if (m_error.isEmpty() && !g_blastSearch->m_cancelRunBlastSearch)
    {
        //These can be slow, so they stop early if the user cancels.
        g_blastSearch->buildHitsFromBlastOutput();
        g_blastSearch->findQueryPaths();
    }

    if (g_blastSearch->m_cancelRunBlastSearch)
        m_error = "BLAST search cancelled.";

    if (m_error.isEmpty())
        g_blastSearch->m_blastQueries.searchOccurred();
    else
        g_blastSearch->clearBlastHits(); //Discard any partial results.

    emit finishedSearch(m_error);
}


void RunBlastSearchWorker::runOneBlastSearch(SequenceType sequenceType)
{
    const bool nucleotide = sequenceType == NUCLEOTIDE;
    const QString blastCommand = nucleotide ? m_blastnCommand : m_tblastnCommand;
    const QString queryFile = g_blastSearch->tempFilePath(nucleotide ? "nucl_queries.fasta" : "prot_queries.fasta");
    m_error = g_blastSearch->m_blastQueries.writeTempFile(queryFile, sequenceType);
    if (!m_error.isEmpty() || g_blastSearch->m_cancelRunBlastSearch)
        return;

    QStringList blastCommandArguments = { "-query", queryFile };
    blastCommandArguments << "-db" << g_blastSearch->tempFilePath("all_nodes.fasta");
    blastCommandArguments << "-outfmt" << "6";
    blastCommandArguments += m_parameters;

    QProcess blast;
    m_error = BlastPrograms::run(blast, blastCommand, blastCommandArguments,
                                 g_blastSearch->m_cancelRunBlastSearch);
    if (m_error.isEmpty() && !g_blastSearch->m_cancelRunBlastSearch)
        g_blastSearch->m_blastOutput += blast.readAllStandardOutput();
}
