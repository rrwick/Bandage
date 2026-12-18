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


#include "blastsearchdialog.h"
#include "ui_blastsearchdialog.h"

#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QString>
#include "../blast/blasthit.h"
#include "../blast/blastquery.h"
#include <QStandardItemModel>
#include "../program/globals.h"
#include "../program/settings.h"
#include "../program/memory.h"
#include "../graph/debruijnnode.h"
#include <QMessageBox>
#include <QDir>
#include "enteroneblastquerydialog.h"
#include "../graph/assemblygraph.h"
#include "../blast/blastsearch.h"
#include "../blast/blastprograms.h"
#include <QTimer>
#ifdef Q_OS_UNIX
#include <pwd.h>
#include <signal.h>
#include <unistd.h>
#endif
#include <QThread>
#include "../blast/buildblastdatabaseworker.h"
#include "../blast/runblastsearchworker.h"
#include "myprogressdialog.h"
#include "colourbutton.h"
#include <QSet>
#include "tablewidgetitemname.h"
#include "tablewidgetitemint.h"
#include "tablewidgetitemdouble.h"
#include "tablewidgetitemshown.h"
#include <QCheckBox>
#include "querypathspushbutton.h"
#include "querypathsdialog.h"
#include "blasthitfiltersdialog.h"

BlastSearchDialog::BlastSearchDialog(QWidget *parent, QString autoQuery) :
    QDialog(parent),
    ui(new Ui::BlastSearchDialog),
    m_queryPathsDialog(0)
{
    ui->setupUi(this);

    setWindowFlags(windowFlags() | Qt::Tool);

    ui->blastHitsTableWidget->m_smallFirstColumn = true;
    ui->blastQueriesTableWidget->m_smallFirstColumn = true;
    ui->blastQueriesTableWidget->m_smallSecondColumn = true;

    setFilterText();

    //Load any previous parameters the user might have entered when previously using this dialog.
    ui->parametersLineEdit->setText(g_settings->blastSearchParameters);

    //If the dialog is given an autoQuery parameter, then it will
    //carry out the entire process on its own.
    if (autoQuery != "")
    {
        buildBlastDatabase(false);

        //Only continue if the database was built.
        if (QFile::exists(g_blastSearch->tempFilePath("all_nodes.fasta")))
        {
            clearAllQueries();
            loadBlastQueriesFromFastaFile(autoQuery);
            runBlastSearches(false);
        }
        QMetaObject::invokeMethod(this, "close", Qt::QueuedConnection);
        return;
    }

    //Prepare the query and hits tables
    ui->blastHitsTableWidget->setHorizontalHeaderLabels(QStringList() << "" << "Query\nname" << "Node\nname" <<
                                                        "Percent\nidentity" << "Alignment\nlength" << "Query\ncover" << "Mis-\nmatches" <<
                                                        "Gap\nopens" << "Query\nstart" << "Query\nend" << "Node\nstart" <<
                                                        "Node\nend" <<"E-\nvalue" << "Bit\nscore");
    QFont font = ui->blastQueriesTableWidget->horizontalHeader()->font();
    font.setBold(true);
    ui->blastQueriesTableWidget->horizontalHeader()->setFont(font);
    ui->blastHitsTableWidget->horizontalHeader()->setFont(font);


    //If a BLAST database already exists, move to step 2.
    QFile databaseFile(g_blastSearch->tempFilePath("all_nodes.fasta"));
    if (databaseFile.exists())
        setUiStep(BLAST_DB_BUILT_BUT_NO_QUERIES);

    //If there isn't a BLAST database, clear the entire temporary directory
    //and move to step 1.
    else
    {
        g_blastSearch->emptyTempDirectory();
        setUiStep(BLAST_DB_NOT_YET_BUILT);
    }

    //If queries already exist, display them and move to step 3.
    if (g_blastSearch->m_blastQueries.m_queries.size() > 0)
    {
        fillQueriesTable();
        setUiStep(READY_FOR_BLAST_SEARCH);
    }

    //If results already exist, display them and move to step 4.
    if (g_blastSearch->m_allHits.size() > 0)
    {
        fillHitsTable();
        setUiStep(BLAST_SEARCH_COMPLETE);
    }

    setInfoTexts();

    connect(ui->buildBlastDatabaseButton, SIGNAL(clicked()), this, SLOT(buildBlastDatabaseInThread()));
    connect(ui->loadQueriesFromFastaButton, SIGNAL(clicked()), this, SLOT(loadBlastQueriesFromFastaFileButtonClicked()));
    connect(ui->enterQueryManuallyButton, SIGNAL(clicked()), this, SLOT(enterQueryManually()));
    connect(ui->clearAllQueriesButton, SIGNAL(clicked()), this, SLOT(clearAllQueries()));
    connect(ui->clearSelectedQueriesButton, SIGNAL(clicked(bool)), this, SLOT(clearSelectedQueries()));
    connect(ui->runBlastSearchButton, SIGNAL(clicked()), this, SLOT(runBlastSearchesInThread()));
    connect(ui->blastQueriesTableWidget, SIGNAL(cellChanged(int,int)), this, SLOT(queryCellChanged(int,int)));
    connect(ui->blastQueriesTableWidget, SIGNAL(itemSelectionChanged()), this, SLOT(queryTableSelectionChanged()));
    connect(ui->blastFiltersButton, SIGNAL(clicked(bool)), this, SLOT(openFiltersDialog()));
}

BlastSearchDialog::~BlastSearchDialog()
{
    //If Bandage is quitting, a database build or search might still be running,
    //so cancel it and wait for it to stop.
    if (m_buildBlastDatabaseThread != 0)
    {
        buildBlastDatabaseCancelled();
        m_buildBlastDatabaseThread->quit();
        m_buildBlastDatabaseThread->wait();
    }
    if (m_blastSearchThread != 0)
    {
        runBlastSearchCancelled();
        m_blastSearchThread->quit();
        m_blastSearchThread->wait();
    }

    delete ui;
    deleteQueryPathsDialog();
}



void BlastSearchDialog::afterWindowShow()
{
    ui->blastQueriesTableWidget->resizeColumns();
    ui->blastHitsTableWidget->resizeColumns();
}

void BlastSearchDialog::clearBlastHits()
{
    g_blastSearch->clearBlastHits();
    deleteQueryPathsDialog();
    ui->blastHitsTableWidget->clearContents();
    while (ui->blastHitsTableWidget->rowCount() > 0)
        ui->blastHitsTableWidget->removeRow(0);
    g_assemblyGraph->clearAllBlastHitPointers();
}

void BlastSearchDialog::fillTablesAfterBlastSearch()
{
    if (g_blastSearch->m_allHits.empty())
        QMessageBox::information(this, "No hits", "No BLAST hits were found for the given queries and parameters.");

    fillQueriesTable();
    fillHitsTable();
}


void BlastSearchDialog::fillQueriesTable()
{
    //Turn off table widget signals for this function so the
    //queryCellChanged slot doesn't get called.
    ui->blastQueriesTableWidget->blockSignals(true);
    ui->blastQueriesTableWidget->setSortingEnabled(false);

    ui->blastQueriesTableWidget->clearContents();

    int queryCount = int(g_blastSearch->m_blastQueries.m_queries.size());
    if (queryCount == 0)
        return;

    ui->blastQueriesTableWidget->setRowCount(queryCount);

    for (int i = 0; i < queryCount; ++i)
        makeQueryRow(i);

    ui->blastQueriesTableWidget->resizeColumns();
    ui->blastQueriesTableWidget->setSortingEnabled(true);

    ui->blastQueriesTableWidget->setSortingEnabled(true);
    ui->blastQueriesTableWidget->blockSignals(false);
}

static void setRowTextColour(QTableWidget * table, int row, int firstTextColumn, bool hidden)
{
    // An empty brush restores the table's own text colour in both light and dark mode.
    const QBrush foreground = hidden ? QBrush(QColor(150, 150, 150)) : QBrush();
    for (int column = firstTextColumn; column < table->columnCount(); ++column)
        table->item(row, column)->setForeground(foreground);
}

void BlastSearchDialog::makeQueryRow(int row)
{
    if (row >= int(g_blastSearch->m_blastQueries.m_queries.size()))
        return;

    BlastQuery * query = g_blastSearch->m_blastQueries.m_queries[row];

    TableWidgetItemName * name = new TableWidgetItemName(query);
    name->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable);

    QTableWidgetItem * type = new QTableWidgetItem(query->getTypeString());
    type->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

    int queryLength = query->getLength();
    TableWidgetItemInt * length = new TableWidgetItemInt(formatIntForDisplay(queryLength), queryLength);
    length->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

    //If the search hasn't yet been run, some of the columns will just have
    //a dash.
    TableWidgetItemInt * hits;
    TableWidgetItemDouble * percent;
    QTableWidgetItem * paths;

    QueryPathsPushButton * pathsButton = 0;
    if (query->wasSearchedFor())
    {
        int hitCount = query->hitCount();
        hits = new TableWidgetItemInt(formatIntForDisplay(hitCount), hitCount);
        percent = new TableWidgetItemDouble(formatDoubleForDisplay(100.0 * query->fractionCoveredByHits(), 2) + "%", query->fractionCoveredByHits());

        //The path count isn't displayed in the TableWidgetItem because it will
        //be shown in a button which will bring up a separate dialog showing a
        //table of the paths.
        int pathCount = query->getPathCount();
        paths = new TableWidgetItemInt("", pathCount);
        paths->setFlags(Qt::ItemIsEnabled);
        pathsButton = new QueryPathsPushButton(pathCount, query);
        connect(pathsButton, SIGNAL(showPathsDialog(BlastQuery*)), this, SLOT(showPathsDialog(BlastQuery*)));
    }
    else
    {
        hits = new TableWidgetItemInt("-", 0);
        percent = new TableWidgetItemDouble("-", 0.0);
        paths = new QTableWidgetItem("-");
    }

    hits->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    percent->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    paths->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

    QTableWidgetItem * colour = new QTableWidgetItem(query->getColour().name());
    ColourButton * colourButton = new ColourButton();
    colourButton->setColour(query->getColour());
    connect(colourButton, SIGNAL(colourChosen(QColor)), query, SLOT(setColour(QColor)));
    connect(colourButton, SIGNAL(colourChosen(QColor)), this, SLOT(fillHitsTable()));

    QWidget * showCheckBoxWidget = new QWidget;
    QCheckBox * showCheckBox = new QCheckBox();
    QHBoxLayout * layout = new QHBoxLayout(showCheckBoxWidget);
    layout->addWidget(showCheckBox);
    layout->setAlignment(Qt::AlignCenter);
    layout->setContentsMargins(0, 0, 0, 0);
    showCheckBoxWidget->setLayout(layout);
    bool queryShown = query->isShown();
    showCheckBox->setChecked(queryShown);
    QTableWidgetItem * show = new TableWidgetItemShown(queryShown);
    show->setFlags(Qt::ItemIsEnabled);
    connect(showCheckBox, SIGNAL(toggled(bool)), query, SLOT(setShown(bool)));
    connect(showCheckBox, SIGNAL(toggled(bool)), this, SLOT(queryShownChanged()));

    ui->blastQueriesTableWidget->setCellWidget(row, 0, colourButton);
    ui->blastQueriesTableWidget->setCellWidget(row, 1, showCheckBoxWidget);
    ui->blastQueriesTableWidget->setItem(row, 0, colour);
    ui->blastQueriesTableWidget->setItem(row, 1, show);
    ui->blastQueriesTableWidget->setItem(row, 2, name);
    ui->blastQueriesTableWidget->setItem(row, 3, type);
    ui->blastQueriesTableWidget->setItem(row, 4, length);
    ui->blastQueriesTableWidget->setItem(row, 5, hits);
    ui->blastQueriesTableWidget->setItem(row, 6, percent);
    ui->blastQueriesTableWidget->setItem(row, 7, paths);
    if (pathsButton != 0)
        ui->blastQueriesTableWidget->setCellWidget(row, 7, pathsButton);
    if (query->isHidden())
        setRowTextColour(ui->blastQueriesTableWidget, row, 2, true);
}


void BlastSearchDialog::fillHitsTable()
{
    ui->blastHitsTableWidget->clearContents();
    ui->blastHitsTableWidget->setSortingEnabled(false);

    int hitCount = g_blastSearch->m_allHits.size();
    ui->blastHitsTableWidget->setRowCount(hitCount);

    if (hitCount == 0)
        return;

    for (int i = 0; i < hitCount; ++i)
    {
        BlastHit * hit = g_blastSearch->m_allHits[i].data();
        BlastQuery * hitQuery = hit->m_query;

        QTableWidgetItem * queryColour = new QTableWidgetItem(hitQuery->getColour().name());
        queryColour->setFlags(Qt::ItemIsEnabled);
        queryColour->setBackground(hitQuery->getColour());

        QTableWidgetItem * queryName = new QTableWidgetItem(hitQuery->getName());
        queryName->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        QTableWidgetItem * nodeName = new QTableWidgetItem(hit->m_node->getName());
        nodeName->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        TableWidgetItemDouble * percentIdentity = new TableWidgetItemDouble(formatDoubleForDisplay(hit->m_percentIdentity, 2) + "%", hit->m_percentIdentity);
        percentIdentity->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        TableWidgetItemInt * alignmentLength = new TableWidgetItemInt(formatIntForDisplay(hit->m_alignmentLength), hit->m_alignmentLength);
        alignmentLength->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        double queryCoverPercent = 100.0 * hit->getQueryCoverageFraction();
        TableWidgetItemDouble * queryCover = new TableWidgetItemDouble(formatDoubleForDisplay(queryCoverPercent, 2) + "%", queryCoverPercent);
        queryCover->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        TableWidgetItemInt * numberMismatches = new TableWidgetItemInt(formatIntForDisplay(hit->m_numberMismatches), hit->m_numberMismatches);
        numberMismatches->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        TableWidgetItemInt * numberGapOpens = new TableWidgetItemInt(formatIntForDisplay(hit->m_numberGapOpens), hit->m_numberGapOpens);
        numberGapOpens->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        TableWidgetItemInt * queryStart = new TableWidgetItemInt(formatIntForDisplay(hit->m_queryStart), hit->m_queryStart);
        queryStart->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        TableWidgetItemInt * queryEnd = new TableWidgetItemInt(formatIntForDisplay(hit->m_queryEnd), hit->m_queryEnd);
        queryEnd->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        TableWidgetItemInt * nodeStart = new TableWidgetItemInt(formatIntForDisplay(hit->m_nodeStart), hit->m_nodeStart);
        nodeStart->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        TableWidgetItemInt * nodeEnd = new TableWidgetItemInt(formatIntForDisplay(hit->m_nodeEnd), hit->m_nodeEnd);
        nodeEnd->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        TableWidgetItemDouble * eValue = new TableWidgetItemDouble(hit->m_eValue.asString(false), hit->m_eValue.toDouble());
        eValue->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        TableWidgetItemDouble * bitScore = new TableWidgetItemDouble(QString::number(hit->m_bitScore), hit->m_bitScore);
        bitScore->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

        ui->blastHitsTableWidget->setItem(i, 0, queryColour);
        ui->blastHitsTableWidget->setItem(i, 1, queryName);
        ui->blastHitsTableWidget->setItem(i, 2, nodeName);
        ui->blastHitsTableWidget->setItem(i, 3, percentIdentity);
        ui->blastHitsTableWidget->setItem(i, 4, alignmentLength);
        ui->blastHitsTableWidget->setItem(i, 5, queryCover);
        ui->blastHitsTableWidget->setItem(i, 6, numberMismatches);
        ui->blastHitsTableWidget->setItem(i, 7, numberGapOpens);
        ui->blastHitsTableWidget->setItem(i, 8, queryStart);
        ui->blastHitsTableWidget->setItem(i, 9, queryEnd);
        ui->blastHitsTableWidget->setItem(i, 10, nodeStart);
        ui->blastHitsTableWidget->setItem(i, 11, nodeEnd);
        ui->blastHitsTableWidget->setItem(i, 12, eValue);
        ui->blastHitsTableWidget->setItem(i, 13, bitScore);
        if (hitQuery->isHidden())
            setRowTextColour(ui->blastHitsTableWidget, i, 1, true);
    }

    ui->blastHitsTableWidget->resizeColumns();
    ui->blastHitsTableWidget->setEnabled(true);
    ui->blastHitsTableWidget->setSortingEnabled(true);
}

#ifdef Q_OS_UNIX
//Desktop launchers often omit PATH entries set by shell startup files.
//Only ask the user's own shell, with a fixed command and no graph or query data.
//An empty list means discovery failed. nullopt means the user cancelled.
static std::optional<QStringList> shellSearchPath(QWidget *parent)
{
    QString shell = qEnvironmentVariable("SHELL");
    if (shell.isEmpty())
    {
        if (const auto *account = getpwuid(getuid()))
            shell = QFile::decodeName(account->pw_shell);
    }
    if (!QDir::isAbsolutePath(shell))
        return QStringList{};

    QString options = "-ilc";
#ifdef Q_OS_LINUX
    //Linux terminal emulators commonly start interactive, non-login Bash.
    //A login Bash skips .bashrc unless the user's profile sources it.
    if (QFileInfo(shell).fileName() == "bash")
        options = "-ic";
#endif

    QProcess process;
    process.setWorkingDirectory(QDir::homePath());
    process.setStandardInputFile(QProcess::nullDevice());
    process.setStandardErrorFile(QProcess::nullDevice());
    //Isolate the shell and its startup commands from Bandage's terminal.
    process.setChildProcessModifier([]() { setsid(); });
    process.start(shell, {options, R"(printf '\000BANDAGE_PATH\000%s\000' "$PATH")"});

    //Avoid flashing a popup for fast startup files. Keep the GUI responsive
    //and give slow or interactive startup scripts a deadline.
    constexpr int delayMs = 100;
    constexpr int timeoutMs = 3000;
    if (!process.waitForFinished(delayMs) && process.state() != QProcess::NotRunning)
    {
        MyProgressDialog progress(parent, "Looking for BLAST+...", true, "Cancel", "Cancelling...",
                                  "Stop looking for BLAST+ in your shell's PATH.");
        QObject::connect(&process, &QProcess::finished, &progress, &QDialog::accept);
        QObject::connect(&progress, &MyProgressDialog::halt, &progress, &QDialog::reject);
        QTimer::singleShot(timeoutMs - delayMs, &progress, &QDialog::reject);
        progress.exec();
        if (process.state() != QProcess::NotRunning)
        {
            //Also stop a startup command the shell might be waiting for.
            if (process.processId() > 0)
                ::kill(-pid_t(process.processId()), SIGKILL);
            process.kill();
            process.waitForFinished();
        }
        if (progress.wasCancelled())
            return std::nullopt;
    }

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
        return QStringList{};

    //Ignore greetings and other output before or after the marked value.
    const auto fields = process.readAllStandardOutput().split('\0');
    const auto marker = fields.indexOf("BANDAGE_PATH");
    if (marker < 1 || marker + 2 >= fields.size())
        return QStringList{};

    QStringList paths;
    for (const QByteArray &entry : fields.at(marker + 1).split(':'))
        if (entry.startsWith('/'))
            paths.append(QFile::decodeName(entry));
    return paths;
}
#endif

bool BlastSearchDialog::findBlastPrograms(BlastPrograms &programs, bool buildingDatabase)
{
    auto missingTool = [&]() -> QString
    {
        if (buildingDatabase)
            return programs.makeblastdb.isEmpty() ? "makeblastdb" : "";
        return programs.missingSearchTool(g_blastSearch->m_blastQueries);
    };

    QString directory = g_memory->blastDirectory;
    if (directory.isEmpty() && !missingTool().isEmpty())
    {
#ifdef Q_OS_UNIX
        if (!g_memory->blastShellPath)
        {
            g_memory->blastShellPath = shellSearchPath(this);
            if (!g_memory->blastShellPath)
                return false;
        }
        if (!g_memory->blastShellPath->isEmpty())
            programs.findMissing(*g_memory->blastShellPath);
#endif
        programs.checkStandardLocations();
    }

    for (;;)
    {
        const QString missing = missingTool();
        if (missing.isEmpty())
        {
            g_memory->blastDirectory = directory;
            return true;
        }

        QString message = "Bandage could not find " + missing;
        if (!directory.isEmpty())
            message += " in " + QDir::toNativeSeparators(directory);
        QMessageBox warning(QMessageBox::Warning, "BLAST+ not found", message + ".",
                            QMessageBox::Cancel, this);
        warning.setTextFormat(Qt::PlainText);
        warning.setInformativeText("Install NCBI BLAST+ or select its bin folder for this session.");
        auto *locate = warning.addButton("Locate BLAST+…", QMessageBox::ActionRole);
        warning.exec();
        if (warning.clickedButton() != locate)
            return false;

        directory = QFileDialog::getExistingDirectory(this, "Choose the BLAST+ bin folder", directory);
        if (directory.isEmpty())
            return false;
        programs = BlastPrograms(directory);
    }
}

void BlastSearchDialog::buildBlastDatabaseInThread()
{
    buildBlastDatabase(true);
}

void BlastSearchDialog::buildBlastDatabase(bool separateThread)
{
    BlastPrograms programs(g_memory->blastDirectory);
    if (!findBlastPrograms(programs, true))
        return;

    setUiStep(BLAST_DB_BUILD_IN_PROGRESS);
    QApplication::processEvents();

    MyProgressDialog * progress = new MyProgressDialog(this, "Building BLAST database...", separateThread, "Cancel build", "Cancelling build...",
                                                       "Clicking this button will stop the BLAST database from being "
                                                       "built.");
    progress->setWindowModality(Qt::WindowModal);
    progress->show();

    if (separateThread)
    {
        m_buildBlastDatabaseThread = new QThread;
        BuildBlastDatabaseWorker * buildBlastDatabaseWorker = new BuildBlastDatabaseWorker(programs.makeblastdb);
        buildBlastDatabaseWorker->moveToThread(m_buildBlastDatabaseThread);

        connect(progress, SIGNAL(halt()), this, SLOT(buildBlastDatabaseCancelled()));
        connect(m_buildBlastDatabaseThread, SIGNAL(started()), buildBlastDatabaseWorker, SLOT(buildBlastDatabase()));
        connect(buildBlastDatabaseWorker, SIGNAL(finishedBuild(QString)), m_buildBlastDatabaseThread, SLOT(quit()));
        connect(buildBlastDatabaseWorker, SIGNAL(finishedBuild(QString)), buildBlastDatabaseWorker, SLOT(deleteLater()));
        connect(buildBlastDatabaseWorker, SIGNAL(finishedBuild(QString)), this, SLOT(blastDatabaseBuildFinished(QString)));
        connect(m_buildBlastDatabaseThread, SIGNAL(finished()), m_buildBlastDatabaseThread, SLOT(deleteLater()));
        connect(m_buildBlastDatabaseThread, SIGNAL(finished()), progress, SLOT(deleteLater()));

        m_buildBlastDatabaseThread->start();
    }
    else
    {
        BuildBlastDatabaseWorker buildBlastDatabaseWorker(programs.makeblastdb);
        buildBlastDatabaseWorker.buildBlastDatabase();
        progress->close();
        delete progress;
        blastDatabaseBuildFinished(buildBlastDatabaseWorker.m_error);
    }
}



void BlastSearchDialog::blastDatabaseBuildFinished(QString error)
{
    if (error != "")
    {
        QMessageBox::warning(this, "Error", error);
        setUiStep(BLAST_DB_NOT_YET_BUILT);
    }
    else
        setUiStep(BLAST_DB_BUILT_BUT_NO_QUERIES);
}


void BlastSearchDialog::buildBlastDatabaseCancelled()
{
    g_blastSearch->m_cancelBuildBlastDatabase = true;
}

void BlastSearchDialog::loadBlastQueriesFromFastaFileButtonClicked()
{
    QStringList fullFileNames = QFileDialog::getOpenFileNames(this, "Load queries FASTA", g_memory->rememberedPath);

    if (fullFileNames.size() > 0) //User did not hit cancel
    {
        for (int i = 0; i < fullFileNames.size(); ++i)
            loadBlastQueriesFromFastaFile(fullFileNames.at(i));
    }
}

void BlastSearchDialog::loadBlastQueriesFromFastaFile(QString fullFileName)
{
    MyProgressDialog * progress = new MyProgressDialog(this, "Loading queries...", false);
    progress->setWindowModality(Qt::WindowModal);
    progress->show();

    int queriesLoaded = g_blastSearch->loadBlastQueriesFromFastaFile(fullFileName);
    if (queriesLoaded > 0)
    {
        clearBlastHits();
        fillQueriesTable();
        g_memory->rememberedPath = QFileInfo(fullFileName).absolutePath();
        setUiStep(READY_FOR_BLAST_SEARCH);
    }

    progress->close();
    delete progress;

    if (queriesLoaded == 0)
        QMessageBox::information(this, "No queries loaded", "No queries could be loaded from the specified file.");
}



void BlastSearchDialog::enterQueryManually()
{
    EnterOneBlastQueryDialog enterOneBlastQueryDialog(this);

    if (enterOneBlastQueryDialog.exec())
    {
        QString queryName = g_blastSearch->cleanQueryName(enterOneBlastQueryDialog.getName());
        g_blastSearch->m_blastQueries.addQuery(new BlastQuery(queryName,
                                                              enterOneBlastQueryDialog.getSequence()));
        clearBlastHits();
        fillQueriesTable();

        setUiStep(READY_FOR_BLAST_SEARCH);
    }
}



void BlastSearchDialog::clearAllQueries()
{
    g_blastSearch->m_blastQueries.clearAllQueries();
    ui->blastQueriesTableWidget->clearContents();
    ui->clearAllQueriesButton->setEnabled(false);

    while (ui->blastQueriesTableWidget->rowCount() > 0)
        ui->blastQueriesTableWidget->removeRow(0);

    clearBlastHits();
    setUiStep(BLAST_DB_BUILT_BUT_NO_QUERIES);
    emit blastChanged();
}


void BlastSearchDialog::clearSelectedQueries()
{
    //Use the table selection to figure out which queries are to be removed.
    //The table cell containing the query name also has a pointer to the
    //actual query, and that's what we use.
    std::vector<BlastQuery *> queriesToRemove;
    QItemSelectionModel * select = ui->blastQueriesTableWidget->selectionModel();
    QModelIndexList selection = select->selectedIndexes();
    QSet<int> rowsWithSelectionSet;
    for (int i = 0; i < selection.size(); ++i)
        rowsWithSelectionSet.insert(selection[i].row());
    for (QSet<int>::const_iterator i = rowsWithSelectionSet.constBegin(); i != rowsWithSelectionSet.constEnd(); ++i)
    {
        int row = *i;
        QTableWidgetItem * tableWidgetItem = ui->blastQueriesTableWidget->item(row, 2);
        TableWidgetItemName * queryNameItem = dynamic_cast<TableWidgetItemName *>(tableWidgetItem);
        if (queryNameItem == 0)
            continue;
        BlastQuery * query = queryNameItem->getQuery();
        queriesToRemove.push_back(query);
    }

    if (queriesToRemove.size() == g_blastSearch->m_blastQueries.m_queries.size())
    {
        clearAllQueries();
        return;
    }

    g_blastSearch->clearSomeQueries(queriesToRemove);

    //Don't keep showing the paths of a query that was removed.
    if (m_queryPathsDialog != 0 && !g_blastSearch->m_blastQueries.isQueryPresent(m_queryPathsDialog->getQuery()))
        deleteQueryPathsDialog();

    fillQueriesTable();
    queryTableSelectionChanged();
    fillHitsTable();
    emit blastChanged();
}

void BlastSearchDialog::runBlastSearchesInThread()
{
    runBlastSearches(true);
}


void BlastSearchDialog::runBlastSearches(bool separateThread)
{
    BlastPrograms programs(g_memory->blastDirectory);
    if (!findBlastPrograms(programs, false))
        return;

    setUiStep(BLAST_SEARCH_IN_PROGRESS);
    clearBlastHits();

    MyProgressDialog * progress = new MyProgressDialog(this, "Running BLAST search...", separateThread, "Cancel search", "Cancelling search...",
                                                       "Clicking this button will stop the BLAST search.");
    progress->setWindowModality(Qt::WindowModal);
    progress->show();

    if (separateThread)
    {
        m_blastSearchThread = new QThread;
        RunBlastSearchWorker * runBlastSearchWorker = new RunBlastSearchWorker(programs.blastn, programs.tblastn, ui->parametersLineEdit->text());
        runBlastSearchWorker->moveToThread(m_blastSearchThread);

        connect(progress, SIGNAL(halt()), this, SLOT(runBlastSearchCancelled()));
        connect(m_blastSearchThread, SIGNAL(started()), runBlastSearchWorker, SLOT(runBlastSearch()));
        connect(runBlastSearchWorker, SIGNAL(finishedSearch(QString)), m_blastSearchThread, SLOT(quit()));
        connect(runBlastSearchWorker, SIGNAL(finishedSearch(QString)), runBlastSearchWorker, SLOT(deleteLater()));
        connect(runBlastSearchWorker, SIGNAL(finishedSearch(QString)), this, SLOT(runBlastSearchFinished(QString)));
        connect(m_blastSearchThread, SIGNAL(finished()), m_blastSearchThread, SLOT(deleteLater()));
        connect(m_blastSearchThread, SIGNAL(finished()), progress, SLOT(deleteLater()));

        m_blastSearchThread->start();
    }
    else
    {
        RunBlastSearchWorker runBlastSearchWorker(programs.blastn, programs.tblastn, ui->parametersLineEdit->text());
        runBlastSearchWorker.runBlastSearch();
        progress->close();
        delete progress;
        runBlastSearchFinished(runBlastSearchWorker.m_error);
    }
}



void BlastSearchDialog::runBlastSearchFinished(QString error)
{
    if (error != "")
    {
        //The previous results were cleared when the search began, so stop
        //showing them in the queries table.
        fillQueriesTable();
        QMessageBox::warning(this, "Error", error);
        setUiStep(READY_FOR_BLAST_SEARCH);
    }
    else
    {
        fillTablesAfterBlastSearch();
        g_settings->blastSearchParameters = ui->parametersLineEdit->text();
        setUiStep(BLAST_SEARCH_COMPLETE);
    }

    emit blastChanged();
}


void BlastSearchDialog::runBlastSearchCancelled()
{
    g_blastSearch->m_cancelRunBlastSearch = true;
}



void BlastSearchDialog::queryCellChanged(int row, int column)
{
    //Suspend signals for this function, as it is might change
    //the cell value again if the new name isn't unique.
    ui->blastQueriesTableWidget->blockSignals(true);

    //If a query name was changed, then we adjust that query name elsewhere.
    if (column == 2)
    {
        //The table might be sorted, so get the query from the name's cell, not
        //from the row number.
        TableWidgetItemName * nameItem = dynamic_cast<TableWidgetItemName *>(ui->blastQueriesTableWidget->item(row, column));
        BlastQuery * query = nameItem->getQuery();

        //Clean the name, as is done for loaded queries.  Otherwise, a space in
        //the name would stop BLAST hits from being matched to the query.
        QString newName = g_blastSearch->cleanQueryName(nameItem->text());
        if (newName != nameItem->text())
            nameItem->setText(newName);

        if (newName != query->getName())
        {
            QString uniqueName = g_blastSearch->m_blastQueries.renameQuery(query, newName);

            //It's possible that the user gave the query a non-unique name, in which
            //case we now have to adjust it.
            if (uniqueName != newName)
                nameItem->setText(uniqueName);

            //Resize the query table columns, as the name new might take up more or less space.
            ui->blastQueriesTableWidget->resizeColumns();

            //If this query's paths are being shown, update the name there too.
            if (m_queryPathsDialog != 0 && m_queryPathsDialog->getQuery() == query)
                m_queryPathsDialog->setQueryLabel();

            //Rebuild the hits table, if necessary, to show the new name.
            if (query->hasHits())
                fillHitsTable();

            emit blastChanged();
        }
    }

    ui->blastQueriesTableWidget->blockSignals(false);
}


void BlastSearchDialog::queryTableSelectionChanged()
{
    //If there are any selected items, then the 'Clear selected' button
    //should be enabled.
    QItemSelectionModel * select = ui->blastQueriesTableWidget->selectionModel();
    bool hasSelection = select->hasSelection();

    ui->clearSelectedQueriesButton->setEnabled(hasSelection);
}



void BlastSearchDialog::setUiStep(BlastUiState blastUiState)
{
    QPixmap tick(":/icons/tick-128.png");
    tick.setDevicePixelRatio(devicePixelRatio()); //This is a workaround for a Qt bug.  Can possibly remove in the future.  https://bugreports.qt.io/browse/QTBUG-46846

    switch (blastUiState)
    {
    case BLAST_DB_NOT_YET_BUILT:
        ui->step1Label->setEnabled(true);
        ui->buildBlastDatabaseButton->setEnabled(true);
        ui->step2Label->setEnabled(false);
        ui->loadQueriesFromFastaButton->setEnabled(false);
        ui->enterQueryManuallyButton->setEnabled(false);
        ui->blastQueriesTableWidget->setEnabled(false);
        ui->blastQueriesTableInfoText->setEnabled(false);
        ui->step3Label->setEnabled(false);
        ui->parametersLabel->setEnabled(false);
        ui->parametersLineEdit->setEnabled(false);
        ui->runBlastSearchButton->setEnabled(false);
        ui->clearAllQueriesButton->setEnabled(false);
        ui->clearSelectedQueriesButton->setEnabled(false);
        ui->hitsLabel->setEnabled(false);
        ui->step1TickLabel->setPixmap(QPixmap());
        ui->step2TickLabel->setPixmap(QPixmap());
        ui->step3TickLabel->setPixmap(QPixmap());
        ui->buildBlastDatabaseInfoText->setEnabled(true);
        ui->loadQueriesFromFastaInfoText->setEnabled(false);
        ui->enterQueryManuallyInfoText->setEnabled(false);
        ui->clearAllQueriesInfoText->setEnabled(false);
        ui->clearSelectedQueriesInfoText->setEnabled(false);
        ui->blastHitsTableWidget->setEnabled(false);
        ui->blastSearchWidget->setEnabled(false);
        ui->blastHitsTableInfoText->setEnabled(false);
        break;

    case BLAST_DB_BUILD_IN_PROGRESS:
        ui->step1Label->setEnabled(true);
        ui->buildBlastDatabaseButton->setEnabled(false);
        ui->step2Label->setEnabled(false);
        ui->loadQueriesFromFastaButton->setEnabled(false);
        ui->enterQueryManuallyButton->setEnabled(false);
        ui->blastQueriesTableWidget->setEnabled(false);
        ui->blastQueriesTableInfoText->setEnabled(false);
        ui->step3Label->setEnabled(false);
        ui->parametersLabel->setEnabled(false);
        ui->parametersLineEdit->setEnabled(false);
        ui->runBlastSearchButton->setEnabled(false);
        ui->clearAllQueriesButton->setEnabled(false);
        ui->clearSelectedQueriesButton->setEnabled(false);
        ui->hitsLabel->setEnabled(false);
        ui->step1TickLabel->setPixmap(QPixmap());
        ui->step2TickLabel->setPixmap(QPixmap());
        ui->step3TickLabel->setPixmap(QPixmap());
        ui->buildBlastDatabaseInfoText->setEnabled(false);
        ui->loadQueriesFromFastaInfoText->setEnabled(false);
        ui->enterQueryManuallyInfoText->setEnabled(false);
        ui->clearAllQueriesInfoText->setEnabled(false);
        ui->clearSelectedQueriesInfoText->setEnabled(false);
        ui->blastHitsTableWidget->setEnabled(false);
        ui->blastSearchWidget->setEnabled(false);
        ui->blastHitsTableInfoText->setEnabled(false);
        break;

    case BLAST_DB_BUILT_BUT_NO_QUERIES:
        ui->step1Label->setEnabled(true);
        ui->buildBlastDatabaseButton->setEnabled(false);
        ui->step2Label->setEnabled(true);
        ui->loadQueriesFromFastaButton->setEnabled(true);
        ui->enterQueryManuallyButton->setEnabled(true);
        ui->blastQueriesTableWidget->setEnabled(true);
        ui->blastQueriesTableInfoText->setEnabled(true);
        ui->step3Label->setEnabled(false);
        ui->parametersLabel->setEnabled(false);
        ui->parametersLineEdit->setEnabled(false);
        ui->runBlastSearchButton->setEnabled(false);
        ui->clearAllQueriesButton->setEnabled(false);
        ui->clearAllQueriesButton->setEnabled(false);
        ui->hitsLabel->setEnabled(false);
        ui->step1TickLabel->setPixmap(tick);
        ui->step2TickLabel->setPixmap(QPixmap());
        ui->step3TickLabel->setPixmap(QPixmap());
        ui->buildBlastDatabaseInfoText->setEnabled(true);
        ui->loadQueriesFromFastaInfoText->setEnabled(true);
        ui->enterQueryManuallyInfoText->setEnabled(true);
        ui->clearSelectedQueriesInfoText->setEnabled(false);
        ui->clearSelectedQueriesInfoText->setEnabled(false);
        ui->blastHitsTableWidget->setEnabled(false);
        ui->blastSearchWidget->setEnabled(false);
        ui->blastHitsTableInfoText->setEnabled(false);
        break;

    case READY_FOR_BLAST_SEARCH:
        ui->step1Label->setEnabled(true);
        ui->buildBlastDatabaseButton->setEnabled(false);
        ui->step2Label->setEnabled(true);
        ui->loadQueriesFromFastaButton->setEnabled(true);
        ui->enterQueryManuallyButton->setEnabled(true);
        ui->blastQueriesTableWidget->setEnabled(true);
        ui->blastQueriesTableInfoText->setEnabled(true);
        ui->step3Label->setEnabled(true);
        ui->parametersLabel->setEnabled(true);
        ui->parametersLineEdit->setEnabled(true);
        ui->runBlastSearchButton->setEnabled(true);
        ui->clearAllQueriesButton->setEnabled(true);
        queryTableSelectionChanged();
        ui->hitsLabel->setEnabled(false);
        ui->step1TickLabel->setPixmap(tick);
        ui->step2TickLabel->setPixmap(tick);
        ui->step3TickLabel->setPixmap(QPixmap());
        ui->buildBlastDatabaseInfoText->setEnabled(true);
        ui->loadQueriesFromFastaInfoText->setEnabled(true);
        ui->enterQueryManuallyInfoText->setEnabled(true);
        ui->clearAllQueriesInfoText->setEnabled(true);
        ui->clearSelectedQueriesInfoText->setEnabled(true);
        ui->blastHitsTableWidget->setEnabled(false);
        ui->blastSearchWidget->setEnabled(true);
        ui->blastHitsTableInfoText->setEnabled(false);
        break;

    case BLAST_SEARCH_IN_PROGRESS:
        ui->step1Label->setEnabled(true);
        ui->buildBlastDatabaseButton->setEnabled(false);
        ui->step2Label->setEnabled(true);
        ui->loadQueriesFromFastaButton->setEnabled(true);
        ui->enterQueryManuallyButton->setEnabled(true);
        ui->blastQueriesTableWidget->setEnabled(true);
        ui->blastQueriesTableInfoText->setEnabled(true);
        ui->step3Label->setEnabled(true);
        ui->parametersLabel->setEnabled(true);
        ui->parametersLineEdit->setEnabled(true);
        ui->runBlastSearchButton->setEnabled(false);
        ui->clearAllQueriesButton->setEnabled(true);
        queryTableSelectionChanged();
        ui->hitsLabel->setEnabled(false);
        ui->step1TickLabel->setPixmap(tick);
        ui->step2TickLabel->setPixmap(tick);
        ui->step3TickLabel->setPixmap(QPixmap());
        ui->buildBlastDatabaseInfoText->setEnabled(true);
        ui->loadQueriesFromFastaInfoText->setEnabled(true);
        ui->enterQueryManuallyInfoText->setEnabled(true);
        ui->clearAllQueriesInfoText->setEnabled(true);
        ui->clearSelectedQueriesInfoText->setEnabled(true);
        ui->blastHitsTableWidget->setEnabled(false);
        ui->blastSearchWidget->setEnabled(true);
        ui->blastHitsTableInfoText->setEnabled(false);
        break;

    case BLAST_SEARCH_COMPLETE:
        ui->step1Label->setEnabled(true);
        ui->buildBlastDatabaseButton->setEnabled(false);
        ui->step2Label->setEnabled(true);
        ui->loadQueriesFromFastaButton->setEnabled(true);
        ui->enterQueryManuallyButton->setEnabled(true);
        ui->blastQueriesTableWidget->setEnabled(true);
        ui->blastQueriesTableInfoText->setEnabled(true);
        ui->step3Label->setEnabled(true);
        ui->parametersLabel->setEnabled(true);
        ui->parametersLineEdit->setEnabled(true);
        ui->runBlastSearchButton->setEnabled(true);
        ui->clearAllQueriesButton->setEnabled(true);
        queryTableSelectionChanged();
        ui->hitsLabel->setEnabled(true);
        ui->step1TickLabel->setPixmap(tick);
        ui->step2TickLabel->setPixmap(tick);
        ui->step3TickLabel->setPixmap(tick);
        ui->buildBlastDatabaseInfoText->setEnabled(true);
        ui->loadQueriesFromFastaInfoText->setEnabled(true);
        ui->enterQueryManuallyInfoText->setEnabled(true);
        ui->clearAllQueriesInfoText->setEnabled(true);
        ui->clearSelectedQueriesInfoText->setEnabled(true);
        ui->blastHitsTableWidget->setEnabled(true);
        ui->blastSearchWidget->setEnabled(true);
        ui->blastHitsTableInfoText->setEnabled(true);
        break;
    }
}



void BlastSearchDialog::setInfoTexts()
{
    QString settingsDialogTitle = "settings";
#ifdef Q_OS_MAC
    settingsDialogTitle = "preferences";
#endif

    ui->buildBlastDatabaseInfoText->setInfoText("This step runs makeblastdb on the contig sequences, "
                                                "preparing them for a BLAST search.<br><br>"
                                                "The database files generated are temporary and will "
                                                "be deleted when Bandage is closed.");

    ui->loadQueriesFromFastaInfoText->setInfoText("Click this button to load a FASTA file. Each "
                                                  "sequence in the FASTA file will be a separate "
                                                  "query.");

    ui->enterQueryManuallyInfoText->setInfoText("Click this button to type or paste a single query sequence.");

    ui->parametersInfoText->setInfoText("Enter additional blastn/tblastn parameters here. "
                                        "Use double quotes around values containing spaces, "
                                        "e.g. -export_search_strategy \"my search.txt\".");

    ui->startBlastSearchInfoText->setInfoText("Click this to conduct search for the above "
                                              "queries on the graph nodes.<br><br>"
                                              "If no parameters were added above, this will run:<br>"
                                              "blastn -query queries.fasta -db all_nodes.fasta -outfmt 6<br><br>"
                                              "If, for example, '-evalue 0.01' was entered in the above "
                                              "parameters field, then this will run:<br>"
                                              "blastn -query queries.fasta -db all_nodes.fasta -outfmt 6 -evalue 0.01<br><br>"
                                              "For protein queries, tblastn will be used instead of blastn.");

    ui->clearSelectedQueriesInfoText->setInfoText("Click this button to remove any selected queries in the below list.");

    ui->clearAllQueriesInfoText->setInfoText("Click this button to remove all queries in the below list.");

    ui->blastQueriesTableInfoText->setInfoText("The BLAST queries are displayed in this table. Before a BLAST search "
                                               "is run, some information about the queries is not yet available and "
                                               "will show a dash.<br><br>"
                                               "<b>Colour</b>: Each query is automatically assigned a colour which is used for the "
                                               "'Blast hits (solid)' graph colour scheme. This colour can be changed by "
                                               "clicking in the table cell.<br><br>"
                                               "<b>Show</b>: if this box is ticked, the query's hits will be able to be viewed "
                                               "on the graph. If this box is not ticked, the query's hits will be hidden "
                                               "on the graph.<br><br>"
                                               "<b>Query name</b>: If a query is loaded from a FASTA file, its name is the sequence "
                                               "ID (the text between the '>' and the first space in the description line). "
                                               "Query names are editable by double clicking in their table cell.<br><br>"
                                               "<b>Type</b>: This is either 'nucl' for nucleotide sequences or 'prot' for protein "
                                               "sequences. Nucleotide sequences will be searched for using blastn, while "
                                               "protein sequences will be search for with tblastn. Both types can be used "
                                               "simultaneously.<br><br>"
                                               "<b>Length</b>: This is the length of the query, in bases (for nucleotide queries) "
                                               "or amino acids (for protein queries).<br><br>"
                                               "<b>Hits</b>: This is the number of BLAST hits acquired for the query.<br><br>"
                                               "<b>Query cover</b>: This is the total fraction of the query captured by all of "
                                               "the BLAST hits. However, the hits may not be proximal to each other. For "
                                               "example, if the first half a query was found in one part of the graph and "
                                               "the second half in a different part, this value would be 100%. This value "
                                               "is equivalent to the 'qcovs' output option in BLAST.<br><br>"
                                               "<b>Paths</b>: These are the number of possible paths through the graph which "
                                               "represent the entire query.  If there is at least one path, you can click on "
                                               "this button to view a table of the paths' properties.");

    ui->blastHitsTableInfoText->setInfoText("The BLAST hits are displayed in this table after a BLAST search is run.<br><br>"
                                            "<b>Query name</b>: This is the name of the BLAST query for the hit.<br><br>"
                                            "<b>Node name</b>: This is the name of the graph node that the query matched.<br><br>"
                                            "<b>Percent identity</b>: This is the sequence similarity over the length of the hit. "
                                            "100% identity means that the query and node are identical over the length of the hit.<br><br>"
                                            "<b>Alignment length</b>: This is the length of the alignment as measured against the "
                                            "node. It is equal to node end minus node start plus one.<br><br>"
                                            "<b>Query cover</b>: This is the fraction of the query covered by the hit. It is "
                                            "equivalent to the 'qcovhsp' output option in BLAST.<br><br>"
                                            "<b>Mismatches</b>: This is the number of locations (bases for nucleotide sequence, "
                                            "amino acids for protein sequences) where the query and node sequences differ.<br><br>"
                                            "<b>Gap opens</b>: This is the number of gaps in the alignment due to either insertions "
                                            "or deletions.<br><br>"
                                            "<b>Query start</b>: This is the position where the alignment starts relative to the query.<br><br>"
                                            "<b>Query end</b>: This is the position where the alignment ends relative to the query.<br><br>"
                                            "<b>Node start</b>: This is the position where the alignment starts relative to the node sequence.<br><br>"
                                            "<b>Node end</b>: This is the position where the alignment ends relative to the node sequence.<br><br>"
                                            "<b>E-value</b>: This is the BLAST-calculated expect value.<br><br>"
                                            "<b>Bit score</b>: This is the BLAST-calculated bit score.");

    ui->blastHitFiltersInfoText->setInfoText("Click the 'Set filters' button to open a dialog where you can set one or more BLAST hit "
                                             "filters.<br><br>"
                                             "These let you exclude BLAST hits using a threshold for alignment length, query coverage, "
                                             "identity, e-value or bit score.");
}



//This function is called whenever a user changed the 'Show' tick box for a
//query.  It does three things:
// 1) Updates the 'shown' status of the TableWidgetItem so the table can be
//    sorted by that column.
// 2) Colours the QTableWidgetItems in the query table to match the query's
//    'shown' status.
// 3) Colours the QTableWidgetItems in the hits table to match the hit's query's
//    'shown' status.
void BlastSearchDialog::queryShownChanged()
{
    ui->blastQueriesTableWidget->blockSignals(true);

    for (int i = 0; i < ui->blastQueriesTableWidget->rowCount(); ++i)
    {
        QString queryName = ui->blastQueriesTableWidget->item(i, 2)->text();
        BlastQuery * query = g_blastSearch->m_blastQueries.getQueryFromName(queryName);
        if (query == 0)
            continue;
        
        QTableWidgetItem * item = ui->blastQueriesTableWidget->item(i, 1);
        TableWidgetItemShown * shownItem = dynamic_cast<TableWidgetItemShown *>(item);

        if (shownItem == 0)
            continue;
        shownItem->m_shown = query->isShown();

        setRowTextColour(ui->blastQueriesTableWidget, i, 2, query->isHidden());
    }

    for (int i = 0; i < ui->blastHitsTableWidget->rowCount(); ++i)
    {
        QString queryName = ui->blastHitsTableWidget->item(i, 1)->text();
        BlastQuery * query = g_blastSearch->m_blastQueries.getQueryFromName(queryName);
        if (query == 0)
            continue;

        setRowTextColour(ui->blastHitsTableWidget, i, 1, query->isHidden());
    }

    ui->blastQueriesTableWidget->blockSignals(false);
    emit blastChanged();
}



void BlastSearchDialog::showPathsDialog(BlastQuery * query)
{
    deleteQueryPathsDialog();

    m_queryPathsDialog = new QueryPathsDialog(this, query);

    connect(m_queryPathsDialog, SIGNAL(selectionChanged()), this, SLOT(queryPathSelectionChangedSlot()));

    m_queryPathsDialog->show();
}

void BlastSearchDialog::deleteQueryPathsDialog()
{
    if (m_queryPathsDialog != 0)
        delete m_queryPathsDialog;
    m_queryPathsDialog = 0;
}

void BlastSearchDialog::queryPathSelectionChangedSlot()
{
    emit queryPathSelectionChanged();
}


void BlastSearchDialog::openFiltersDialog()
{
    BlastHitFiltersDialog filtersDialog(this);
    filtersDialog.setWidgetsFromSettings();

    if (filtersDialog.exec()) //The user clicked OK
    {
        filtersDialog.setSettingsFromWidgets();
        setFilterText();
    }
}

void BlastSearchDialog::setFilterText()
{
    ui->blastHitFiltersLabel->setText("Current filters: " + BlastHitFiltersDialog::getFilterText());
}
