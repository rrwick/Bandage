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


#include "querypaths.h"
#include "commoncommandlinefunctions.h"
#include "../program/settings.h"
#include "../graph/assemblygraph.h"
#include "../blast/blastsearch.h"
#include "../program/textfile.h"
#include <QDateTime>
#include <QFileInfo>
#include <QTemporaryDir>

struct QueryResultFile
{
    explicit QueryResultFile(const QString &path) : filename(path) {}

    QString filename;
    QFile file;
    QTextStream out;
};


int bandageQueryPaths(QStringList arguments)
{
    QTextStream out(stdout);
    QTextStream err(stderr);

    if (checkForHelp(arguments))
    {
        printQueryPathsUsage(&out, false);
        return 0;
    }

    if (checkForHelpAll(arguments))
    {
        printQueryPathsUsage(&out, true);
        return 0;
    }

    if (arguments.size() < 3)
    {
        printQueryPathsUsage(&err, false);
        return 1;
    }

    QString graphFilename = arguments.at(0);
    arguments.pop_front();
    if (!checkIfFileExists(graphFilename))
    {
        outputText("Bandage error: " + graphFilename + " does not exist.", &err);
        return 1;
    }

    QString queriesFilename = arguments.at(0);
    arguments.pop_front();
    if (!checkIfFileExists(queriesFilename))
    {
        outputText("Bandage error: " + queriesFilename + " does not exist.", &err);
        return 1;
    }
    g_settings->blastQueryFilename = queriesFilename;

    //Ensure that the --query option isn't used, as that would overwrite the
    //queries file that is a positional argument.
    if (isOptionPresent("--query", &arguments))
    {
        err << "Bandage error: the --query option cannot be used with Bandage querypaths." << Qt::endl;
        return 1;
    }

    QString outputPrefix = arguments.at(0);
    arguments.pop_front();

    QString error = checkForInvalidQueryPathsOptions(arguments);
    if (error.length() > 0)
    {
        outputText("Bandage error: " + error, &err);
        return 1;
    }

    bool pathFasta = false;
    bool hitsFasta = false;
    parseQueryPathsOptions(arguments, &pathFasta, &hitsFasta);

    // Stage ordinary files on the destination filesystem so they inherit
    // normal output permissions and can be renamed without copying.
    QTemporaryDir staging(QFileInfo(outputPrefix + ".tsv").absolutePath() + "/.bandage-XXXXXX");
    if (!staging.isValid())
    {
        err << "Bandage error: Could not save " << outputPrefix << ".tsv: " << staging.errorString() << Qt::endl;
        return 1;
    }

    QueryResultFile table(outputPrefix + ".tsv");
    QueryResultFile paths(outputPrefix + "_paths.fasta");
    QueryResultFile hits(outputPrefix + "_hits.fasta");
    QList<QueryResultFile *> outputs;
    if (pathFasta)
        outputs << &paths;
    if (hitsFasta)
        outputs << &hits;
    outputs << &table; // Publish the table last, after the files it references.

    for (auto *output : outputs)
    {
        if (QFile::exists(output->filename))
        {
            outputText("Bandage error: " + output->filename + " already exists.", &err);
            return 1;
        }
    }

    QDateTime startTime = QDateTime::currentDateTime();

    out << Qt::endl << "(" << QDateTime::currentDateTime().toString("dd MMM yyyy hh:mm:ss") << ") Loading graph...        " << Qt::flush;

    if (!g_assemblyGraph->loadGraphFromFile(graphFilename, &error))
    {
        err << "Bandage error: could not load " << graphFilename << ": " << error << Qt::endl;
        return 1;
    }
    out << "done" << Qt::endl;

    out << "(" << QDateTime::currentDateTime().toString("dd MMM yyyy hh:mm:ss") << ") Running BLAST search... " << Qt::flush;
    QString blastError = g_blastSearch->doAutoBlastSearch();
    if (blastError != "")
    {
        err << Qt::endl << blastError << Qt::endl;
        return 1;
    }
    out << "done" << Qt::endl;
    out << "(" << QDateTime::currentDateTime().toString("dd MMM yyyy hh:mm:ss") << ") Saving results...       " << Qt::flush;

    for (auto *output : outputs)
    {
        output->file.setFileName(staging.filePath(QFileInfo(output->filename).fileName()));
        if (!output->file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            err << "Bandage error: " << textSaveError(output->filename, output->file) << Qt::endl;
            return 1;
        }
        output->out.setDevice(&output->file);
    }
    QTextStream &tableOut = table.out;

    //Write the TSV header line.
    tableOut << "Query\t"
                "Path\t"
                "Length\t"
                "Query covered by path\t"
                "Query covered by hits\t"
                "Mean hit identity\t"
                "Total hit mismatches\t"
                "Total hit gap opens\t"
                "Relative length\t"
                "Length discrepancy\t"
                "E-value product\t";

    //If the user asked for a separate path sequence file, then the last column
    //will be a reference to that sequence ID.  If not, the sequence will go in
    //the table.
    if (pathFasta)
        tableOut << "Sequence ID\n";
    else
        tableOut << "Sequence\n";

    for (size_t i = 0; i < g_blastSearch->m_blastQueries.m_queries.size(); ++i)
    {
        BlastQuery * query = g_blastSearch->m_blastQueries.m_queries[i];
        QList<BlastQueryPath> queryPaths = query->getPaths();

        for (int j = 0; j < queryPaths.size(); ++j)
        {
            BlastQueryPath queryPath = queryPaths[j];
            Path path = queryPath.getPath();

            tableOut << query->getName() << "\t";
            tableOut << path.getString(true) << "\t";
            tableOut << QString::number(path.getLength()) << "\t";
            tableOut << QString::number(100.0 * queryPath.getPathQueryCoverage()) << "%\t";
            tableOut << QString::number(100.0 * queryPath.getHitsQueryCoverage()) << "%\t";
            tableOut << QString::number(queryPath.getMeanHitPercIdentity()) << "%\t";
            tableOut << QString::number(queryPath.getTotalHitMismatches()) << "\t";
            tableOut << QString::number(queryPath.getTotalHitGapOpens()) << "\t";
            tableOut << QString::number(100.0 * queryPath.getRelativePathLength()) << "%\t";
            tableOut << queryPath.getAbsolutePathLengthDifferenceString(false) << "\t";
            tableOut << queryPath.getEvalueProduct().asString(false) << "\t";

            const QByteArray sequence = path.getPathSequence();
            const QString pathSequenceID = query->getName() + "_" + QString::number(j+1);
            if (pathFasta)
            {
                paths.out << ">" << pathSequenceID << "\n" << AssemblyGraph::addNewlinesToSequence(sequence);
                tableOut << pathSequenceID << "\n";
            }
            else
                tableOut << sequence << "\n";

            if (hitsFasta)
            {
                const auto pathHits = queryPath.getHits();
                for (int k = 0; k < pathHits.size(); ++k)
                    hits.out << ">" << pathSequenceID << "_" << QString::number(k+1) << "\n"
                             << AssemblyGraph::addNewlinesToSequence(pathHits[k]->getNodeSequence());
            }
        }
    }

    for (auto *output : outputs)
    {
        if (!flushTextFile(output->out, output->file))
        {
            err << "Bandage error: " << textSaveError(output->filename, output->file) << Qt::endl;
            return 1;
        }
    }

    // rename refuses to overwrite a file created during the search.
    QStringList published;
    for (auto *output : outputs)
    {
        if (!output->file.rename(output->filename))
        {
            err << "Bandage error: " << textSaveError(output->filename, output->file) << Qt::endl;
            for (const QString &path : published)
                if (!QFile::remove(path))
                    err << "Could not remove partial result " << path << Qt::endl;
            return 1;
        }
        published << output->filename;
    }

    out << "done" << Qt::endl;

    out << Qt::endl << "Results:      " + table.filename << Qt::endl;
    if (pathFasta)
        out << "              " + paths.filename << Qt::endl;
    if (hitsFasta)
        out << "              " + hits.filename << Qt::endl;

    out << Qt::endl << "Summary: Total BLAST queries:           " << g_blastSearch->m_blastQueries.getQueryCount() << Qt::endl;
    out << "         Queries with found paths:      " << g_blastSearch->m_blastQueries.getQueryCountWithAtLeastOnePath() << Qt::endl;
    out << "         Total query paths:             " << g_blastSearch->m_blastQueries.getQueryPathCount() << Qt::endl;

    out << Qt::endl << "Elapsed time: " << getElapsedTime(startTime, QDateTime::currentDateTime()) << Qt::endl;

    return 0;
}


void printQueryPathsUsage(QTextStream * out, bool all)
{
    QStringList text;

    text << "Bandage querypaths searches for queries in the graph using BLAST and outputs the results to a tab-delimited file.";
    text << "";
    text << "Usage:    Bandage querypaths <graph> <queries> <output_prefix> [options]";
    text << "";
    text << "Positional parameters:";
    text << "<graph>             A graph file of any type supported by Bandage";
    text << "<queries>           A FASTA file of one or more BLAST queries";
    text << "<output_prefix>     The output file prefix (used to create the '.tsv' output file, and possibly FASTA files as well, depending on options)";
    text << "";
    text << "Options:  --pathfasta         Put all query path sequences in a multi-FASTA file, not in the TSV file";
    text << "--hitsfasta         Produce a multi-FASTA file of all BLAST hits in the query paths";
    text << "";

    getCommonHelp(&text);
    if (all)
        getSettingsUsage(&text);
    getOnlineHelpMessage(&text);

    outputText(text, out);
}



QString checkForInvalidQueryPathsOptions(QStringList arguments)
{
    checkOptionWithoutValue("--pathfasta", &arguments);
    checkOptionWithoutValue("--hitsfasta", &arguments);

    QString error = checkForInvalidOrExcessSettings(&arguments);
    if (error.length() > 0) return error;

    return checkForInvalidOrExcessSettings(&arguments);
}



void parseQueryPathsOptions(QStringList arguments, bool * pathFasta,
                            bool * hitsFasta)
{
    int pathFastaIndex = arguments.indexOf("--pathfasta");
    *pathFasta = (pathFastaIndex > -1);

    int hitsFastaIndex = arguments.indexOf("--hitsfasta");
    *hitsFasta = (hitsFastaIndex > -1);

    parseSettings(arguments);
}
