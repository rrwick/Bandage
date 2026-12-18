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


#include "blastsearch.h"
#include "blastprograms.h"
#include "../graph/assemblygraph.h"
#include <QDir>
#include <QRegularExpression>
#include "buildblastdatabaseworker.h"
#include "runblastsearchworker.h"
#include "../program/settings.h"
#include <QApplication>
#include "../graph/debruijnnode.h"
#include "../program/memory.h"
#include <math.h>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

void BlastSearch::clearBlastHits()
{
    m_allHits.clear();
    m_blastQueries.clearSearchResults();
    m_blastOutput = "";
}

void BlastSearch::cleanUp()
{
    clearBlastHits();
    m_blastQueries.clearAllQueries();
    emptyTempDirectory();
}

//This function uses the contents of m_blastOutput (the raw output from the
//BLAST search) to construct the BlastHit objects.
//It looks at the filters to possibly exclude hits which fail to meet user-
//defined thresholds.
void BlastSearch::buildHitsFromBlastOutput()
{
    QStringList blastHitList = m_blastOutput.split("\n", Qt::SkipEmptyParts);

    for (int i = 0; i < blastHitList.size(); ++i)
    {
        if (m_cancelRunBlastSearch)
            return;

        QString hitString = blastHitList[i];
        QStringList alignmentParts = hitString.split('\t');

        if (alignmentParts.size() < 12)
            continue;

        QString queryName = alignmentParts[0];
        QString nodeLabel = alignmentParts[1];
        double percentIdentity = alignmentParts[2].toDouble();
        int alignmentLength = alignmentParts[3].toInt();
        int numberMismatches = alignmentParts[4].toInt();
        int numberGapOpens = alignmentParts[5].toInt();
        int queryStart = alignmentParts[6].toInt();
        int queryEnd = alignmentParts[7].toInt();
        int nodeStart = alignmentParts[8].toInt();
        int nodeEnd = alignmentParts[9].toInt();
        SciNot eValue(alignmentParts[10]);
        double bitScore = alignmentParts[11].toDouble();

        //Only save BLAST hits that are on forward strands.
        if (nodeStart > nodeEnd)
            continue;

        QString nodeName = getNodeNameFromString(nodeLabel);
        DeBruijnNode * node;
        if (g_assemblyGraph->m_deBruijnGraphNodes.contains(nodeName))
            node = g_assemblyGraph->m_deBruijnGraphNodes[nodeName];
        else
            continue;

        BlastQuery * query = g_blastSearch->m_blastQueries.getQueryFromName(queryName);
        if (query == 0)
            continue;

        QSharedPointer<BlastHit> hit(new BlastHit(query, node, percentIdentity, alignmentLength,
                                                  numberMismatches, numberGapOpens, queryStart, queryEnd,
                                                  nodeStart, nodeEnd, eValue, bitScore));

        //Check the user-defined filters.
        if (g_settings->blastAlignmentLengthFilter.on &&
                alignmentLength < g_settings->blastAlignmentLengthFilter)
            continue;
        if (g_settings->blastQueryCoverageFilter.on)
        {
            double hitCoveragePercentage = 100.0 * hit->getQueryCoverageFraction();
            if (hitCoveragePercentage < g_settings->blastQueryCoverageFilter)
                continue;
        }
        if (g_settings->blastIdentityFilter.on &&
                percentIdentity < g_settings->blastIdentityFilter)
            continue;
        if (g_settings->blastEValueFilter.on &&
                eValue > g_settings->blastEValueFilter)
                continue;
        if (g_settings->blastBitScoreFilter.on &&
                bitScore < g_settings->blastBitScoreFilter)
            continue;

        m_allHits.push_back(hit);
        query->addHit(hit);
    }
}


//This function looks at each BLAST query and tries to find a path through
//the graph which covers the maximal amount of the query.
void BlastSearch::findQueryPaths()
{
    m_blastQueries.findQueryPaths();
}



QString BlastSearch::getNodeNameFromString(QString nodeString)
{
    QStringList nodeStringParts = nodeString.split("_");

    //The node string format should look like this:
    //NODE_nodename_length_123_cov_1.23

    if (nodeStringParts.size() < 6)
        return "";

    if (nodeStringParts.size() == 6)
        return nodeStringParts[1];

    //If the code got here, there are more than 6 parts.  This means there are
    //underscores in the node name (happens a lot with Trinity graphs).  So we
    //need to pull out the parts which consitute the name.
    int underscoreCount = nodeStringParts.size() - 6;
    QString nodeName = "";
    for (int i = 0; i <= underscoreCount; ++i)
    {
        nodeName += nodeStringParts[1+i];
        if (i < underscoreCount)
            nodeName += "_";
    }
    return nodeName;
}


void BlastSearch::clearSomeQueries(std::vector<BlastQuery *> queriesToRemove)
{
    //Remove any hits that are for queries that will be deleted.
    QList< QSharedPointer<BlastHit> >::iterator i = m_allHits.begin();
    while (i != m_allHits.end())
    {
        BlastQuery * hitQuery = (*i)->m_query;
        bool hitIsForDeletedQuery = (std::find(queriesToRemove.begin(), queriesToRemove.end(), hitQuery) != queriesToRemove.end());
        if (hitIsForDeletedQuery)
            i = m_allHits.erase(i);
        else
            ++i;
    }

    //Now actually delete the queries.
    m_blastQueries.clearSomeQueries(queriesToRemove);
}



// BLAST can fail on the full database path even when passed relative filenames.
// Qt uses forward slashes for directory separators, including on Windows.
static QString blastTempParent(const QString &preferred)
{
    const QString temp = QDir::tempPath();
    for (const QString &path : {preferred, temp})
        if (!path.contains(' ') && !path.contains('\\'))
            return path;

#ifdef Q_OS_WIN
    // A profile name may contain spaces. Short names aren't always available.
    wchar_t buffer[MAX_PATH];
    const auto path = QDir::toNativeSeparators(temp).toStdWString();
    const DWORD size = GetShortPathNameW(path.c_str(), buffer, MAX_PATH);
    if (!size || size >= MAX_PATH)
        return {};
    const QString alias = QDir::fromNativeSeparators(QString::fromWCharArray(buffer));
    return alias.contains(' ') ? QString() : alias;
#else
    return "/tmp";
#endif
}

bool BlastSearch::createTempDirectory(const QString &parentDirectory)
{
    if (m_tempDirectory)
        return true;

    const QDir preferred(parentDirectory);
    if (!preferred.exists())
        return false;
    const QString parent = blastTempParent(preferred.absolutePath());
    if (parent.isEmpty())
        return false;

    const QString pattern = QDir(parent).absoluteFilePath("bandage_temp-XXXXXX");
    m_tempDirectory.reset(new QTemporaryDir(pattern));
    if (!m_tempDirectory->isValid())
    {
        m_tempDirectory.reset();
        return false;
    }

    m_blastQueries.createTempQueryFiles(*m_tempDirectory);
    return true;
}

QString BlastSearch::tempDirectoryError()
{
#ifdef Q_OS_WIN
    return "Could not create a BLAST temporary directory. Check write permissions and set TMP and TEMP to a folder without spaces.";
#else
    return "Could not create a BLAST temporary directory. Check write permissions and set TMPDIR to a path without spaces or backslashes.";
#endif
}

QString BlastSearch::tempFilePath(const QString &name) const
{
    return m_tempDirectory ? m_tempDirectory->filePath(name) : QString();
}

void BlastSearch::emptyTempDirectory()
{
    if (!m_tempDirectory)
        return;

    QDir tempDirectory(m_tempDirectory->path());
    tempDirectory.setFilter(QDir::Files);
    foreach(QString dirFile, tempDirectory.entryList())
        tempDirectory.remove(dirFile);
}


static QString missingProgramError(const QString &name)
{
    return "Error: Could not find " + name + ". Install NCBI BLAST+ or add its bin directory to PATH.";
}

//This function carries out the entire BLAST search procedure automatically, without user input.
//It returns an error string which is empty if all goes well.
QString BlastSearch::doAutoBlastSearch()
{
    // CLI searches prefer the working directory. Reuse an existing directory.
    if (!createTempDirectory(QDir::currentPath()))
        return tempDirectoryError();

    cleanUp();

    BlastPrograms programs;
    programs.checkStandardLocations();
    if (programs.makeblastdb.isEmpty())
        return missingProgramError("makeblastdb");

    BuildBlastDatabaseWorker buildBlastDatabaseWorker(programs.makeblastdb);
    buildBlastDatabaseWorker.buildBlastDatabase();
    if (buildBlastDatabaseWorker.m_error != "")
        return buildBlastDatabaseWorker.m_error;

    loadBlastQueriesFromFastaFile(g_settings->blastQueryFilename);

    const QString missing = programs.missingSearchTool(m_blastQueries);
    if (!missing.isEmpty())
        return missingProgramError(missing);

    RunBlastSearchWorker runBlastSearchWorker(programs.blastn, programs.tblastn, g_settings->blastSearchParameters);
    runBlastSearchWorker.runBlastSearch();
    if (runBlastSearchWorker.m_error != "")
        return runBlastSearchWorker.m_error;

    blastQueryChanged("all");

    return "";
}


//This function returns the number of queries loaded from the FASTA file.
int BlastSearch::loadBlastQueriesFromFastaFile(QString fullFileName)
{
    int queriesBefore = int(g_blastSearch->m_blastQueries.m_queries.size());

    std::vector<QString> queryNames;
    std::vector<QByteArray> querySequences;
    AssemblyGraph::readFastaOrFastqFile(fullFileName, &queryNames, &querySequences);

    for (size_t i = 0; i < queryNames.size(); ++i)
    {
        QApplication::processEvents();

        //We only use the part of the query name up to the first space.
        QStringList queryNameParts = queryNames[i].split(" ");
        QString queryName;
        if (queryNameParts.size() > 0)
            queryName = cleanQueryName(queryNameParts[0]);

        g_blastSearch->m_blastQueries.addQuery(new BlastQuery(queryName,
                                                              querySequences[i]));
    }

    int queriesAfter = int(g_blastSearch->m_blastQueries.m_queries.size());
    return queriesAfter - queriesBefore;
}


QString BlastSearch::cleanQueryName(QString queryName)
{
    //Replace whitespace with underscores
    queryName = queryName.replace(QRegularExpression("\\s"), "_");

    //Remove any dots from the end of the query name.  BLAST doesn't
    //include them in its results, so if we don't remove them, then
    //we won't be able to find a match between the query name and
    //the BLAST hit.
    while (queryName.length() > 0 && queryName[queryName.size() - 1] == '.')
        queryName = queryName.left(queryName.size() - 1);

    return queryName;
}

void BlastSearch::blastQueryChanged(QString queryName)
{
    g_assemblyGraph->clearAllBlastHitPointers();

    std::vector<BlastQuery *> queries;

    //If "all" is selected, then we'll display each of the BLAST queries
    if (queryName == "all")
        queries = g_blastSearch->m_blastQueries.m_queries;

    //If only one query is selected, then just display that one.
    else
    {
        BlastQuery * query = g_blastSearch->m_blastQueries.getQueryFromName(queryName);
        if (query != 0)
            queries.push_back(query);
    }

    //We now filter out any queries that have been hidden by the user.
    std::vector<BlastQuery *> shownQueries;
    for (size_t i = 0; i < queries.size(); ++i)
    {
        BlastQuery * query = queries[i];
        if (query->isShown())
            shownQueries.push_back(query);
    }

    //Add the blast hit pointers to nodes that have a hit for
    //the selected target(s).
    for (size_t i = 0; i < shownQueries.size(); ++i)
    {
        BlastQuery * query = shownQueries[i];
        for (int j = 0; j < g_blastSearch->m_allHits.size(); ++j)
        {
            BlastHit * hit = g_blastSearch->m_allHits[j].data();
            if (hit->m_query == query)
                hit->m_node->addBlastHit(hit);
        }
    }
}
