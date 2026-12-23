//Copyright 2015 Ryan Wick

//This file is part of Bandage.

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


#include <QtTest/QtTest>
#include <algorithm>
#include <cmath>
#include <QBuffer>
#include <QCheckBox>
#include <QColorSpace>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#ifdef Q_OS_MACOS
#include <QFileOpenEvent>
#endif
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QScrollBar>
#include <QSvgGenerator>
#include <QSvgRenderer>
#include <QTableWidget>
#include <QWindow>
#include <QDebug>
#include "ogdf/basic/Graph.h"
#include "ogdf/basic/GraphAttributes.h"
#include "ogdf/energybased/FMMMLayout.h"
#include "../graph/assemblygraph.h"
#include "../program/batchedsvggenerator.h"
#include "../program/imagewriter.h"
#include "../program/settings.h"
#include "../blast/blastsearch.h"
#include "../blast/blastprograms.h"
#include "../blast/buildblastdatabaseworker.h"
#include "../blast/runblastsearchworker.h"
#include "../ui/blasthitfiltersdialog.h"
#include "../ui/blastsearchdialog.h"
#include "../ui/mainwindow.h"
#include "../ui/mygraphicsview.h"
#include "../ui/myprogressdialog.h"
#include "../ui/querypathsdialog.h"
#include "../ui/tablewidgetitemname.h"
#include "../program/memory.h"
#include "../graph/debruijnnode.h"
#include "../graph/debruijnedge.h"
#include "../graph/graphicsitemedge.h"
#include "../graph/graphicsitemnode.h"
#include "../graph/ogdfnode.h"
#include "../program/globals.h"
#include "../command_line/commoncommandlinefunctions.h"

class BandageTests : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void loadFastg();
    void loadLastGraph();
    void loadTrinity();
    void pathFunctionsOnLastGraph();
    void pathFunctionsOnFastg();
    void pathFunctionsOnGfaSequencesInGraph();
    void pathFunctionsOnGfaSequencesInFasta();
    void graphLocationFunctions();
    void splitCsv();
    void loadCsvData();
    void loadCsvDataTrinity();
    void loadCsvLabelsAndColours();
    void csvColourCategories();
    void csvImportFailure();
    void saveFailure_data();
    void saveFailure();
    void svgBatches();
    void svgBatchFailure();
    void svgBatchShortWrite();
    void imageSizeLimits_data();
    void imageSizeLimits();
    void nodeWidthAndZoom();
    void zoomToSelection();
    void queryFileValidation();
    void blastTempDirectory();
    void blastTempFileFailures();
    void blastProgramDiscovery();
    void blastMissingPrograms();
#ifdef Q_OS_UNIX
    void blastShellDiscovery();
#endif
    void blastLocateMissingTool();
    void blastProgramLaunchFailure();
    void blastSearch_data();
    void blastSearch();
    void blastTableColours();
    void blastFailedSearch();
    void blastDialogClosedDuringSearch();
    void blastCancelledBeforeStart();
    void blastCancelledWhileRunning();
    void blastCancelledAfterRunning();
    void progressDialogParent();
    void progressDialogEscape();
    void progressDialogClose();
    void simpleComponentLayout_data();
    void simpleComponentLayout();
    void layoutStiffness();
    void stiffLayoutFreeTipAndShortSegment();
    void treeLayout();
    void treeLayoutExceptions();
    void branchedCycleLayout();
    void shortBranchedCycle();
    void bubbleTreeLayout_data();
    void bubbleTreeLayout();
    void untwistSplit_data();
    void untwistSplit();
    void nodeShapeAfterEdits_data();
    void nodeShapeAfterEdits();
    void nearlyStraightNodeShape();
    void duplicateNodePicking();
    void nodeNameLabels_data();
    void nodeNameLabels();
    void nodeNameRendering();
    void layoutCancelled();
    void quitDuringLayout();
#ifdef Q_OS_MACOS
    void finderOpen();
    void finderOpenDuringLayout();
#endif
    void tabOrder();
    void blastQueryBoxAfterGraphEdit();
    void blastQueryBoxAfterRename();
    void blastRenameSortedQueries();
    void blastRenameWithSpaces();
    void blastFailedAutoSearch();
    void blastPathsDialogAfterClearing();
    void blastPathsDialogAfterRename();
    void blastSearchFilters();
    void graphScope();
    void commandLineAntialiasing();
    void commandLineSettings();
    void scientificNotationOptions();
    void sciNotComparisons();
    void graphEdits();
    void velvetToGfa();
    void spadesToGfa();
    void saveGfaWithoutSequence_data();
    void saveGfaWithoutSequence();
    void mergeNodesOnGfa();
    void mergeHairpins_data();
    void mergeHairpins();
    void hairpinBlocksMerge();
    void changeNodeNames();
    void changeNodeDepths();
    void blastQueryPaths();
    void bandageInfo();


private:
    void createGlobals();
    QString testDirectory;
    DeBruijnEdge * getEdgeFromNodeNames(QString startingNodeName,
                                        QString endingNodeName);
    bool doCircularSequencesMatch(QByteArray s1, QByteArray s2);
};




void BandageTests::initTestCase()
{
    const QString fixture = QFINDTESTDATA("test.fastg");
    QVERIFY2(!fixture.isEmpty(), "Could not locate the tests directory");
    testDirectory = QFileInfo(fixture).absolutePath() + "/";
}

void BandageTests::loadFastg()
{
    createGlobals();
    bool fastgGraphLoaded = g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg");

    //Check that the graph loaded properly.
    QCOMPARE(fastgGraphLoaded, true);

    //Check that the appropriate number of nodes/edges are present.
    QCOMPARE(g_assemblyGraph->m_deBruijnGraphNodes.size(), 88);
    QCOMPARE(g_assemblyGraph->m_deBruijnGraphEdges.size(), 118);

    //Check the length of a couple nodes.
    DeBruijnNode * node1 = g_assemblyGraph->m_deBruijnGraphNodes["1+"];
    DeBruijnNode * node28 = g_assemblyGraph->m_deBruijnGraphNodes["28-"];
    QCOMPARE(node1->getLength(), 6070);
    QCOMPARE(node28->getLength(), 79);
}


void BandageTests::loadLastGraph()
{
    createGlobals();
    bool lastGraphLoaded = g_assemblyGraph->loadGraphFromFile(testDirectory + "test.LastGraph");

    //Check that the graph loaded properly.
    QCOMPARE(lastGraphLoaded, true);

    //Check that the appropriate number of nodes/edges are present.
    QCOMPARE(g_assemblyGraph->m_deBruijnGraphNodes.size(), 34);
    QCOMPARE(g_assemblyGraph->m_deBruijnGraphEdges.size(), 32);

    //Check the length of a couple nodes.
    DeBruijnNode * node1 = g_assemblyGraph->m_deBruijnGraphNodes["1+"];
    DeBruijnNode * node14 = g_assemblyGraph->m_deBruijnGraphNodes["14-"];
    QCOMPARE(node1->getLength(), 2000);
    QCOMPARE(node14->getLength(), 60);
}



void BandageTests::loadTrinity()
{
    createGlobals();
    bool trinityLoaded = g_assemblyGraph->loadGraphFromFile(testDirectory + "test.Trinity.fasta");

    //Check that the graph loaded properly.
    QCOMPARE(trinityLoaded, true);

    //Check that the appropriate number of nodes/edges are present.
    QCOMPARE(g_assemblyGraph->m_deBruijnGraphNodes.size(), 1170);
    QCOMPARE(g_assemblyGraph->m_deBruijnGraphEdges.size(), 1056);

    //Check the length of a couple nodes.
    DeBruijnNode * node10241 = g_assemblyGraph->m_deBruijnGraphNodes["4|c4_10241+"];
    DeBruijnNode * node3901 = g_assemblyGraph->m_deBruijnGraphNodes["19|c0_3901-"];
    QCOMPARE(node10241->getLength(), 1186);
    QCOMPARE(node3901->getLength(), 1);
}


//LastGraph files have no overlap in the edges, so these tests look at paths
//where the connections are simple.
void BandageTests::pathFunctionsOnLastGraph()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.LastGraph"));

    QString pathStringFailure;
    Path testPath1 = Path::makeFromString("(1996) 9+, 13+ (5)", false, &pathStringFailure);
    Path testPath2 = Path::makeFromString("(1996) 9+, 13+ (5)", false, &pathStringFailure);
    Path testPath3 = Path::makeFromString("(1996) 9+, 13+ (6)", false, &pathStringFailure);
    Path testPath4 = Path::makeFromString("9+, 13+, 14-", false, &pathStringFailure);

    DeBruijnNode * node4Minus = g_assemblyGraph->m_deBruijnGraphNodes["4-"];
    DeBruijnNode * node9Plus = g_assemblyGraph->m_deBruijnGraphNodes["9+"];
    DeBruijnNode * node13Plus = g_assemblyGraph->m_deBruijnGraphNodes["13+"];
    DeBruijnNode * node14Minus = g_assemblyGraph->m_deBruijnGraphNodes["14+"];
    DeBruijnNode * node7Plus = g_assemblyGraph->m_deBruijnGraphNodes["7+"];

    QCOMPARE(testPath1.getLength(), 10);
    QCOMPARE(testPath1.getPathSequence(), QByteArray("GACCTATAGA"));
    QCOMPARE(testPath1.isEmpty(), false);
    QCOMPARE(testPath1.isCircular(), false);
    QCOMPARE(testPath1 == testPath2, true);
    QCOMPARE(testPath1 == testPath3, false);
    QCOMPARE(testPath1.haveSameNodes(testPath3), true);
    QCOMPARE(testPath1.hasNodeSubset(testPath4), true);
    QCOMPARE(testPath4.hasNodeSubset(testPath1), false);
    QCOMPARE(testPath1.getString(true), QString("(1996) 9+, 13+ (5)"));
    QCOMPARE(testPath1.getString(false), QString("(1996)9+,13+(5)"));
    QCOMPARE(testPath4.getString(true), QString("9+, 13+, 14-"));
    QCOMPARE(testPath4.getString(false), QString("9+,13+,14-"));
    QCOMPARE(testPath1.containsEntireNode(node13Plus), false);
    QCOMPARE(testPath4.containsEntireNode(node13Plus), true);
    QCOMPARE(testPath4.isInMiddleOfPath(node13Plus), true);
    QCOMPARE(testPath4.isInMiddleOfPath(node14Minus), false);
    QCOMPARE(testPath4.isInMiddleOfPath(node9Plus), false);

    Path testPath4Extended;
    QCOMPARE(testPath4.canNodeFitOnEnd(node7Plus, &testPath4Extended), true);
    QCOMPARE(testPath4Extended.getString(true), QString("9+, 13+, 14-, 7+"));
    QCOMPARE(testPath4.canNodeFitAtStart(node4Minus, &testPath4Extended), true);
    QCOMPARE(testPath4Extended.getString(true), QString("4-, 9+, 13+, 14-"));
}



//FASTG files have overlaps in the edges, so these tests look at paths where
//the overlap has to be removed from the path sequence.
void BandageTests::pathFunctionsOnFastg()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));

    QString pathStringFailure;
    Path testPath1 = Path::makeFromString("(50234) 6+, 26+, 23+, 26+, 24+ (200)", false, &pathStringFailure);
    Path testPath2 = Path::makeFromString("26+, 23+", true, &pathStringFailure);
    QCOMPARE(testPath1.getLength(), 1764);
    QCOMPARE(testPath2.getLength(), 1387);
    QCOMPARE(testPath1.isCircular(), false);
    QCOMPARE(testPath2.isCircular(), true);
}


//This function tests paths on a GFA file which keeps its sequences in the GFA
//file.
void BandageTests::pathFunctionsOnGfaSequencesInGraph()
{
    createGlobals();
    bool gfaLoaded = g_assemblyGraph->loadGraphFromFile(testDirectory + "test_plasmids.gfa");
    QCOMPARE(gfaLoaded, true);

    //Check that the number of nodes/edges.
    QCOMPARE(g_assemblyGraph->m_deBruijnGraphNodes.size(), 18);
    QCOMPARE(g_assemblyGraph->m_deBruijnGraphEdges.size(), 24);

    //Check a couple short paths.
    QString pathStringFailure;

    Path testPath1 = Path::makeFromString("232+, 277+", false, &pathStringFailure);
    QByteArray testPath1Sequence = "CCTTATACGAAGCCCAGGTTAATCCTGGGCTTTTTGTTGAATCTGATCATTGGTAGCAAACAGATCAGGATTGGTAATTTTGATGTTTTCCTGACAACTCCTGCAAAGCATCAGCCCAGCAAAAAGTTGTACATGTTCCGTTGATTCACAGAAGGCACATGGCTTAGGAAAAGAGATGATATTGGCTGAATTGACTAATTCTGTTGACATAAGAAGTAACCTTGGATTGTACATATTTATTTTTAATAAATTTCAATACTTTATACCTAATTTAGCCACTAAAATTTGTACATTATTGTATAATCCATGTGTACATATTATTTTTTATAATTTTCATTCACTTAGACCCAAAATAGTATTTATTTTTGTACAACACCATGTACAGAACAATAATCATATAAATCAAATTTTTAGCATAAAAAAGTCCATTAATTTTGTACACAATTCTGAAACTTAAAAATCTAAACTTTCATCAATTTTTTTCATAATTTCAATAAATTAACCTTAATTTTAAGATATATTCTGAAATTTGGTTTGAAAGCTGTTTTTACATTATATTTCAATACTTTAAATCAAAAAATTGGATATTTTTTGAAAAACTCAATGAAAGTTTATTTTTTATTTAAAAACAACTAGTTATATTAGTTTTTATCCATTTTTTTGAAACAGTTTCTATATGATAAAAAAACCTATAAAAACCATATCTAGCAAAGGTTTGAGGGTTATCATCTTTAGATGCGTGGTGTGTGACAAAAAAATCCCGGCATGTGCCGGATTCTGGATTAGAAAATTGGCTAAAGTGACGTAGGACTGGTGCTTGGTTTTACATGGAAAAAAGTATTTATTTTCTGGTTTATAAAAACGTAAAAAGATCAGTTTTTGTTCATTCATCCAGGTTAAAAATTTCAACCTAAAACTTTAATTATGAAAAGCTTCACAGAAAGCATTCAAATGCGATTTAAGAGCCTTTATCTAAAAAACATAGATCTTATAGCGAAAAACAGAAAACAGCTCAAAAAACGCAAAAGAGAGTGAAGTAAAGAGATGTTTTGACTTTAGATAGCTGCATAGAGCGAGTGTCTACGAGCGAACTATCAAAATTTGCGTCTAGACTCTCTGAAAAACATTTTTTTGCCCTCTTTAGCCTAAGAAAGCTTAATTTTCATGCAGAAATTTGCTCCTGGACCGAGCGTAGCGAGAAAAAAAGCTCATGAGCGAAGCGAATTCCGAGTTGCTTTTGCTTTTTCTTAAAGTCACGCAAGTATTAACCAAAAAATTGCCCCGACGAACTGAGCGAAAGCGAAGTTCAATAGAGTTTGAGCGAAGCGAAAACCAAGGGC";
    Path testPath2 = Path::makeFromString("277-, 232-", false, &pathStringFailure);
    QByteArray testPath2Sequence = "GCCCTTGGTTTTCGCTTCGCTCAAACTCTATTGAACTTCGCTTTCGCTCAGTTCGTCGGGGCAATTTTTTGGTTAATACTTGCGTGACTTTAAGAAAAAGCAAAAGCAACTCGGAATTCGCTTCGCTCATGAGCTTTTTTTCTCGCTACGCTCGGTCCAGGAGCAAATTTCTGCATGAAAATTAAGCTTTCTTAGGCTAAAGAGGGCAAAAAAATGTTTTTCAGAGAGTCTAGACGCAAATTTTGATAGTTCGCTCGTAGACACTCGCTCTATGCAGCTATCTAAAGTCAAAACATCTCTTTACTTCACTCTCTTTTGCGTTTTTTGAGCTGTTTTCTGTTTTTCGCTATAAGATCTATGTTTTTTAGATAAAGGCTCTTAAATCGCATTTGAATGCTTTCTGTGAAGCTTTTCATAATTAAAGTTTTAGGTTGAAATTTTTAACCTGGATGAATGAACAAAAACTGATCTTTTTACGTTTTTATAAACCAGAAAATAAATACTTTTTTCCATGTAAAACCAAGCACCAGTCCTACGTCACTTTAGCCAATTTTCTAATCCAGAATCCGGCACATGCCGGGATTTTTTTGTCACACACCACGCATCTAAAGATGATAACCCTCAAACCTTTGCTAGATATGGTTTTTATAGGTTTTTTTATCATATAGAAACTGTTTCAAAAAAATGGATAAAAACTAATATAACTAGTTGTTTTTAAATAAAAAATAAACTTTCATTGAGTTTTTCAAAAAATATCCAATTTTTTGATTTAAAGTATTGAAATATAATGTAAAAACAGCTTTCAAACCAAATTTCAGAATATATCTTAAAATTAAGGTTAATTTATTGAAATTATGAAAAAAATTGATGAAAGTTTAGATTTTTAAGTTTCAGAATTGTGTACAAAATTAATGGACTTTTTTATGCTAAAAATTTGATTTATATGATTATTGTTCTGTACATGGTGTTGTACAAAAATAAATACTATTTTGGGTCTAAGTGAATGAAAATTATAAAAAATAATATGTACACATGGATTATACAATAATGTACAAATTTTAGTGGCTAAATTAGGTATAAAGTATTGAAATTTATTAAAAATAAATATGTACAATCCAAGGTTACTTCTTATGTCAACAGAATTAGTCAATTCAGCCAATATCATCTCTTTTCCTAAGCCATGTGCCTTCTGTGAATCAACGGAACATGTACAACTTTTTGCTGGGCTGATGCTTTGCAGGAGTTGTCAGGAAAACATCAAAATTACCAATCCTGATCTGTTTGCTACCAATGATCAGATTCAACAAAAAGCCCAGGATTAACCTGGGCTTCGTATAAGG";
    QCOMPARE(testPath1.getPathSequence(), testPath1Sequence);
    QCOMPARE(testPath2.getPathSequence(), testPath2Sequence);
}


//This function tests paths on a GFA file which keeps its sequences in a
//separate FASTA file.
void BandageTests::pathFunctionsOnGfaSequencesInFasta()
{
    createGlobals();
    bool gfaLoaded = g_assemblyGraph->loadGraphFromFile(testDirectory + "test_plasmids_separate_sequences.gfa");
    QCOMPARE(gfaLoaded, true);

    //Check that the number of nodes/edges.
    QCOMPARE(g_assemblyGraph->m_deBruijnGraphNodes.size(), 18);
    QCOMPARE(g_assemblyGraph->m_deBruijnGraphEdges.size(), 24);

    //Since a node sequence hasn't be required yet, the nodes should still have
    //just '*' for their sequence. But they should still report the correct
    //length.
    DeBruijnNode * node282Plus = g_assemblyGraph->m_deBruijnGraphNodes["282+"];
    DeBruijnNode * node282Minus = g_assemblyGraph->m_deBruijnGraphNodes["282-"];
    QCOMPARE(node282Plus->sequenceIsMissing(), true);
    QCOMPARE(node282Minus->sequenceIsMissing(), true);
    QCOMPARE(node282Plus->getLength(), 1819);
    QCOMPARE(node282Minus->getLength(), 1819);

    //Check a couple short paths.
    QString pathStringFailure;
    Path testPath1 = Path::makeFromString("232+, 277+", false, &pathStringFailure);
    QByteArray testPath1Sequence = "CCTTATACGAAGCCCAGGTTAATCCTGGGCTTTTTGTTGAATCTGATCATTGGTAGCAAACAGATCAGGATTGGTAATTTTGATGTTTTCCTGACAACTCCTGCAAAGCATCAGCCCAGCAAAAAGTTGTACATGTTCCGTTGATTCACAGAAGGCACATGGCTTAGGAAAAGAGATGATATTGGCTGAATTGACTAATTCTGTTGACATAAGAAGTAACCTTGGATTGTACATATTTATTTTTAATAAATTTCAATACTTTATACCTAATTTAGCCACTAAAATTTGTACATTATTGTATAATCCATGTGTACATATTATTTTTTATAATTTTCATTCACTTAGACCCAAAATAGTATTTATTTTTGTACAACACCATGTACAGAACAATAATCATATAAATCAAATTTTTAGCATAAAAAAGTCCATTAATTTTGTACACAATTCTGAAACTTAAAAATCTAAACTTTCATCAATTTTTTTCATAATTTCAATAAATTAACCTTAATTTTAAGATATATTCTGAAATTTGGTTTGAAAGCTGTTTTTACATTATATTTCAATACTTTAAATCAAAAAATTGGATATTTTTTGAAAAACTCAATGAAAGTTTATTTTTTATTTAAAAACAACTAGTTATATTAGTTTTTATCCATTTTTTTGAAACAGTTTCTATATGATAAAAAAACCTATAAAAACCATATCTAGCAAAGGTTTGAGGGTTATCATCTTTAGATGCGTGGTGTGTGACAAAAAAATCCCGGCATGTGCCGGATTCTGGATTAGAAAATTGGCTAAAGTGACGTAGGACTGGTGCTTGGTTTTACATGGAAAAAAGTATTTATTTTCTGGTTTATAAAAACGTAAAAAGATCAGTTTTTGTTCATTCATCCAGGTTAAAAATTTCAACCTAAAACTTTAATTATGAAAAGCTTCACAGAAAGCATTCAAATGCGATTTAAGAGCCTTTATCTAAAAAACATAGATCTTATAGCGAAAAACAGAAAACAGCTCAAAAAACGCAAAAGAGAGTGAAGTAAAGAGATGTTTTGACTTTAGATAGCTGCATAGAGCGAGTGTCTACGAGCGAACTATCAAAATTTGCGTCTAGACTCTCTGAAAAACATTTTTTTGCCCTCTTTAGCCTAAGAAAGCTTAATTTTCATGCAGAAATTTGCTCCTGGACCGAGCGTAGCGAGAAAAAAAGCTCATGAGCGAAGCGAATTCCGAGTTGCTTTTGCTTTTTCTTAAAGTCACGCAAGTATTAACCAAAAAATTGCCCCGACGAACTGAGCGAAAGCGAAGTTCAATAGAGTTTGAGCGAAGCGAAAACCAAGGGC";
    Path testPath2 = Path::makeFromString("277-, 232-", false, &pathStringFailure);
    QByteArray testPath2Sequence = "GCCCTTGGTTTTCGCTTCGCTCAAACTCTATTGAACTTCGCTTTCGCTCAGTTCGTCGGGGCAATTTTTTGGTTAATACTTGCGTGACTTTAAGAAAAAGCAAAAGCAACTCGGAATTCGCTTCGCTCATGAGCTTTTTTTCTCGCTACGCTCGGTCCAGGAGCAAATTTCTGCATGAAAATTAAGCTTTCTTAGGCTAAAGAGGGCAAAAAAATGTTTTTCAGAGAGTCTAGACGCAAATTTTGATAGTTCGCTCGTAGACACTCGCTCTATGCAGCTATCTAAAGTCAAAACATCTCTTTACTTCACTCTCTTTTGCGTTTTTTGAGCTGTTTTCTGTTTTTCGCTATAAGATCTATGTTTTTTAGATAAAGGCTCTTAAATCGCATTTGAATGCTTTCTGTGAAGCTTTTCATAATTAAAGTTTTAGGTTGAAATTTTTAACCTGGATGAATGAACAAAAACTGATCTTTTTACGTTTTTATAAACCAGAAAATAAATACTTTTTTCCATGTAAAACCAAGCACCAGTCCTACGTCACTTTAGCCAATTTTCTAATCCAGAATCCGGCACATGCCGGGATTTTTTTGTCACACACCACGCATCTAAAGATGATAACCCTCAAACCTTTGCTAGATATGGTTTTTATAGGTTTTTTTATCATATAGAAACTGTTTCAAAAAAATGGATAAAAACTAATATAACTAGTTGTTTTTAAATAAAAAATAAACTTTCATTGAGTTTTTCAAAAAATATCCAATTTTTTGATTTAAAGTATTGAAATATAATGTAAAAACAGCTTTCAAACCAAATTTCAGAATATATCTTAAAATTAAGGTTAATTTATTGAAATTATGAAAAAAATTGATGAAAGTTTAGATTTTTAAGTTTCAGAATTGTGTACAAAATTAATGGACTTTTTTATGCTAAAAATTTGATTTATATGATTATTGTTCTGTACATGGTGTTGTACAAAAATAAATACTATTTTGGGTCTAAGTGAATGAAAATTATAAAAAATAATATGTACACATGGATTATACAATAATGTACAAATTTTAGTGGCTAAATTAGGTATAAAGTATTGAAATTTATTAAAAATAAATATGTACAATCCAAGGTTACTTCTTATGTCAACAGAATTAGTCAATTCAGCCAATATCATCTCTTTTCCTAAGCCATGTGCCTTCTGTGAATCAACGGAACATGTACAACTTTTTGCTGGGCTGATGCTTTGCAGGAGTTGTCAGGAAAACATCAAAATTACCAATCCTGATCTGTTTGCTACCAATGATCAGATTCAACAAAAAGCCCAGGATTAACCTGGGCTTCGTATAAGG";

    //Check the paths sequences. Doing so will trigger the loading of node
    //sequences from the FASTA file.
    QCOMPARE(testPath1.getPathSequence(), testPath1Sequence);
    QCOMPARE(testPath2.getPathSequence(), testPath2Sequence);

    //Now that the paths have been accessed, the node sequences should be
    //loaded (even the ones not in the path).
    QCOMPARE(node282Plus->sequenceIsMissing(), false);
    QCOMPARE(node282Minus->sequenceIsMissing(), false);
    QCOMPARE(node282Plus->getLength(), 1819);
    QCOMPARE(node282Minus->getLength(), 1819);
}


void BandageTests::graphLocationFunctions()
{
    //First do some tests with a FASTG, where the overlap results in a simpler
    //sitations: all positions have a reverse complement position in the
    //reverse complement node.
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));
    DeBruijnNode * node12Plus = g_assemblyGraph->m_deBruijnGraphNodes["12+"];
    DeBruijnNode * node3Plus = g_assemblyGraph->m_deBruijnGraphNodes["3+"];

    GraphLocation location1(node12Plus, 1);
    GraphLocation revCompLocation1 = location1.reverseComplementLocation();

    QCOMPARE(location1.getBase(), 'C');
    QCOMPARE(revCompLocation1.getBase(), 'G');
    QCOMPARE(revCompLocation1.getPosition(), 394);

    GraphLocation location2 = GraphLocation::endOfNode(node3Plus);
    QCOMPARE(location2.getPosition(), 5869);

    location2.moveLocation(-1);
    QCOMPARE(location2.getPosition(), 5868);

    location2.moveLocation(2);
    QCOMPARE(location2.getNode()->getName(), QString("38-"));
    QCOMPARE(location2.getPosition(), 1);

    GraphLocation location3;
    QCOMPARE(location2.isNull(), false);
    QCOMPARE(location3.isNull(), true);

    //Now look at a LastGraph file which is more complex.  Because of the
    //offset, reverse complement positions can be in different nodes and may
    //not even exist.
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.LastGraph"));
    int kmer = g_assemblyGraph->m_kmer;
    DeBruijnNode * node13Plus = g_assemblyGraph->m_deBruijnGraphNodes["13+"];
    DeBruijnNode * node8Minus = g_assemblyGraph->m_deBruijnGraphNodes["8-"];

    GraphLocation location4 = GraphLocation::startOfNode(node13Plus);
    QCOMPARE(location4.getBase(), 'A');
    QCOMPARE(location4.getPosition(), 1);

    GraphLocation revCompLocation4 = location4.reverseComplementLocation();
    QCOMPARE(revCompLocation4.getBase(), 'T');
    QCOMPARE(revCompLocation4.getNode()->getName(), QString("13-"));
    QCOMPARE(revCompLocation4.getPosition(), node13Plus->getLength() - kmer + 1);

    GraphLocation location5 = GraphLocation::endOfNode(node8Minus);
    GraphLocation location6 = location5;
    location6.moveLocation(-60);
    GraphLocation revCompLocation5 = location5.reverseComplementLocation();
    GraphLocation revCompLocation6 = location6.reverseComplementLocation();
    QCOMPARE(revCompLocation5.isNull(), true);
    QCOMPARE(revCompLocation6.isNull(), false);
    QCOMPARE(revCompLocation6.getNode()->getName(), QString("8+"));
    QCOMPARE(revCompLocation6.getPosition(), 1);
}



void BandageTests::splitCsv()
{
    createGlobals();
    QCOMPARE(g_assemblyGraph->splitCsv(""), QStringList{""});
    QCOMPARE(g_assemblyGraph->splitCsv(",a,,b,,"), QStringList({"", "a", "", "b", "", ""}));
    QCOMPARE(g_assemblyGraph->splitCsv("\"a,b\",\"\",\"say \"\"hi\"\"\",end"),
             QStringList({"a,b", "", "say \"hi\"", "end"}));
    QCOMPARE(g_assemblyGraph->splitCsv("a,b\t\t\"c\td\"\t", '\t'),
             QStringList({"a,b", "", "c\td", ""}));
}

void BandageTests::loadCsvData()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));

    QString errormsg;
    QStringList columns;
    bool coloursLoaded = false;
    QVERIFY(g_assemblyGraph->loadCSV(testDirectory + "test.csv", &columns, &errormsg, &coloursLoaded));

    DeBruijnNode * node6Plus = g_assemblyGraph->m_deBruijnGraphNodes["6+"];
    DeBruijnNode * node6Minus = g_assemblyGraph->m_deBruijnGraphNodes["6-"];
    DeBruijnNode * node7Plus = g_assemblyGraph->m_deBruijnGraphNodes["7+"];
    DeBruijnNode * node4Plus = g_assemblyGraph->m_deBruijnGraphNodes["4+"];
    DeBruijnNode * node4Minus = g_assemblyGraph->m_deBruijnGraphNodes["4-"];
    DeBruijnNode * node3Plus = g_assemblyGraph->m_deBruijnGraphNodes["3+"];
    DeBruijnNode * node5Minus = g_assemblyGraph->m_deBruijnGraphNodes["5-"];
    DeBruijnNode * node8Plus = g_assemblyGraph->m_deBruijnGraphNodes["8+"];
    DeBruijnNode * node9Plus = g_assemblyGraph->m_deBruijnGraphNodes["9+"];

    QCOMPARE(columns, QStringList({"DATA1", "DATA2", "DATA3"}));
    QCOMPARE(errormsg, QString("2 rows in the CSV file were skipped because their node names "
                               "did not match any node in the graph."));

    QCOMPARE(node6Plus->getCsvLine(0), QString("SIX_PLUS"));
    QCOMPARE(node6Plus->getCsvLine(1), QString("6plus"));
    QCOMPARE(node6Plus->getCsvLine(2), QString("plus6"));
    QCOMPARE(node9Plus->getCsvLine(3), QString(""));
    QCOMPARE(node9Plus->getCsvLine(25), QString(""));

    QCOMPARE(node6Minus->getCsvLine(0), QString("SIX_MINUS"));
    QCOMPARE(node6Minus->getCsvLine(1), QString("6minus"));
    QCOMPARE(node6Minus->getCsvLine(2), QString("minus6"));

    QCOMPARE(node7Plus->getCsvLine(0), QString("SEVEN_PLUS"));
    QCOMPARE(node7Plus->getCsvLine(1), QString("7plus"));
    QCOMPARE(node7Plus->getCsvLine(2), QString("plus7"));

    QCOMPARE(node4Plus->getCsvLine(0), QString("FOUR_PLUS"));
    QCOMPARE(node4Plus->getCsvLine(1), QString("4plus"));
    QCOMPARE(node4Plus->getCsvLine(2), QString("plus4"));

    QCOMPARE(node4Minus->getCsvLine(0), QString("FOUR_MINUS"));
    QCOMPARE(node4Minus->getCsvLine(1), QString("4minus"));
    QCOMPARE(node4Minus->getCsvLine(2), QString("minus4"));

    QCOMPARE(node3Plus->getCsvLine(0), QString("THREE_PLUS"));
    QCOMPARE(node3Plus->getCsvLine(1), QString("3plus"));
    QCOMPARE(node3Plus->getCsvLine(2), QString("plus3"));

    QCOMPARE(node5Minus->getCsvLine(0), QString("FIVE_MINUS"));
    QCOMPARE(node5Minus->getCsvLine(1), QString(""));
    QCOMPARE(node5Minus->getCsvLine(2), QString(""));

    QCOMPARE(node8Plus->getCsvLine(0), QString("EIGHT_PLUS"));
    QCOMPARE(node8Plus->getCsvLine(1), QString("8plus"));
    QCOMPARE(node8Plus->getCsvLine(2), QString("plus8"));

    QCOMPARE(node9Plus->getCsvLine(0), QString("NINE_PLUS"));
    QCOMPARE(node9Plus->getCsvLine(1), QString("9plus"));
    QCOMPARE(node9Plus->getCsvLine(2), QString("plus9"));
    QCOMPARE(node9Plus->getCsvLine(3), QString(""));
    QCOMPARE(node9Plus->getCsvLine(4), QString(""));
    QCOMPARE(node9Plus->getCsvLine(5), QString(""));
}


void BandageTests::loadCsvDataTrinity()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.Trinity.fasta"));

    QString errormsg;
    QStringList columns;
    bool coloursLoaded = false;
    QVERIFY(g_assemblyGraph->loadCSV(testDirectory + "test.Trinity.csv", &columns, &errormsg, &coloursLoaded));

    DeBruijnNode * node3912Plus = g_assemblyGraph->m_deBruijnGraphNodes["19|c0_3912+"];
    DeBruijnNode * node3912Minus = g_assemblyGraph->m_deBruijnGraphNodes["19|c0_3912-"];
    DeBruijnNode * node3914Plus = g_assemblyGraph->m_deBruijnGraphNodes["19|c0_3914+"];
    DeBruijnNode * node3915Plus = g_assemblyGraph->m_deBruijnGraphNodes["19|c0_3915+"];
    DeBruijnNode * node3923Plus = g_assemblyGraph->m_deBruijnGraphNodes["19|c0_3923+"];
    DeBruijnNode * node3924Plus = g_assemblyGraph->m_deBruijnGraphNodes["19|c0_3924+"];
    DeBruijnNode * node3940Plus = g_assemblyGraph->m_deBruijnGraphNodes["19|c0_3940+"];

    QCOMPARE(columns, QStringList{"DATA"});

    QCOMPARE(node3912Plus->getCsvLine(0), QString("3912PLUS"));
    QCOMPARE(node3912Minus->getCsvLine(0), QString("3912MINUS"));
    QCOMPARE(node3914Plus->getCsvLine(0), QString("3914PLUS"));
    QCOMPARE(node3915Plus->getCsvLine(0), QString("3915PLUS"));
    QCOMPARE(node3923Plus->getCsvLine(0), QString("3923PLUS"));
    QCOMPARE(node3924Plus->getCsvLine(0), QString("3924PLUS"));
    QCOMPARE(node3940Plus->getCsvLine(0), QString("3940PLUS"));
}

void BandageTests::loadCsvLabelsAndColours()
{
    createGlobals();
    MainWindow window;
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    QVERIFY(QMetaObject::invokeMethod(&window, "loadGraph", Q_ARG(QString, testDirectory + "test.fastg")));
    auto * node6 = g_assemblyGraph->m_deBruijnGraphNodes.value("6+");
    auto * node7 = g_assemblyGraph->m_deBruijnGraphNodes.value("7+");
    auto * node8 = g_assemblyGraph->m_deBruijnGraphNodes.value("8+");
    QVERIFY(node6 && node7 && node8);
    node6->setCustomColour(QColor("red"));

    QTemporaryFile csv;
    QVERIFY(csv.open());
    const QByteArray data = "Node,\"Label, short\",Colour,Notes\n"
                            "6,,,\"after two blanks\"\n"
                            "7,\"seven, \"\"VII\"\"\",#123456,\n"
                            "8,eight,\"\",last\n";
    QCOMPARE(csv.write(data), data.size());
    csv.close();
    QVERIFY(QMetaObject::invokeMethod(&window, "loadCSV", Q_ARG(QString, csv.fileName())));

    auto * columns = window.findChild<QComboBox *>("csvComboBox");
    QVERIFY(columns);
    QCOMPARE(columns->count(), 3);
    QCOMPARE(columns->itemText(0), QString("Label, short"));
    QCOMPARE(columns->itemText(1), QString("Colour"));
    QCOMPARE(columns->itemText(2), QString("Notes"));
    QCOMPARE(node6->getAllCsvData(), QStringList({"", "", "after two blanks"}));
    QCOMPARE(node7->getAllCsvData(), QStringList({"seven, \"VII\"", "#123456", ""}));
    QCOMPARE(node8->getAllCsvData(), QStringList({"eight", "", "last"}));
    QCOMPARE(g_settings->nodeColourScheme, CUSTOM_COLOURS);
    QCOMPARE(node6->getCustomColour(), QColor("red"));
    QCOMPARE(node7->getCustomColour(), QColor("#123456"));
    QVERIFY(!node8->hasCustomColour());
}

void BandageTests::csvColourCategories()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.Trinity.fasta"));
    const auto palette = getPresetColours();
    const int count = int(palette.size());
    const auto nodes = g_assemblyGraph->m_deBruijnGraphNodes.values();
    QVERIFY(count > 1 && nodes.size() >= count + 3);

    QTemporaryFile csv;
    QVERIFY(csv.open());
    QTextStream out(&csv);
    out << "Node,Color\n";
    for (int i = 0; i < count + 2; ++i)
        out << nodes[i]->getName() << ",group" << i << "\n";
    out << nodes[count + 2]->getName() << ",group1\n";
    out.flush();
    csv.close();

    QStringList columns;
    QString message;
    bool coloursLoaded = false;
    QVERIFY(g_assemblyGraph->loadCSV(csv.fileName(), &columns, &message, &coloursLoaded));
    QVERIFY(coloursLoaded);
    QVERIFY(message.isEmpty());
    for (int i = 0; i < count + 2; ++i)
        QCOMPARE(nodes[i]->getCustomColour(), palette[i % count]);
    QCOMPARE(nodes[count + 2]->getCustomColour(), palette[1]);
}

void BandageTests::csvImportFailure()
{
    createGlobals();
    MainWindow window;
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    QVERIFY(QMetaObject::invokeMethod(&window, "loadGraph", Q_ARG(QString, testDirectory + "test.fastg")));
    auto * node = g_assemblyGraph->m_deBruijnGraphNodes.value("6+");
    auto * columns = window.findChild<QComboBox *>("csvComboBox");
    QVERIFY(node && columns);

    QString message;
    QTimer dismiss;
    connect(&dismiss, &QTimer::timeout, &window, [&]()
    {
        if (auto * box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
        {
            message = box->text();
            box->accept();
        }
    });
    dismiss.start(10);

    QTemporaryFile csv;
    QVERIFY(csv.open());
    QVERIFY(csv.write("Node,Colour,Label\n6,red,original\n") > 0);
    csv.close();
    QVERIFY(QMetaObject::invokeMethod(&window, "loadCSV", Q_ARG(QString, csv.fileName())));
    QVERIFY(message.isEmpty());
    columns->setCurrentIndex(1);

    QTemporaryFile invalid;
    QVERIFY(invalid.open());
    QVERIFY(invalid.write("Not a CSV\n") > 0);
    invalid.close();
    for (const QString & path : {invalid.fileName(), invalid.fileName() + ".missing"})
    {
        message.clear();
        QVERIFY(QMetaObject::invokeMethod(&window, "loadCSV", Q_ARG(QString, path)));
        QCOMPARE(node->getCsvLine(1), QString("original"));
        QCOMPARE(node->getCustomColour(), QColor("red"));
        QCOMPARE(columns->currentText(), QString("Label"));
        QCOMPARE(g_settings->displayNodeCsvDataCol, 1);
        QVERIFY(message.contains(QFileInfo(path).fileName()));
        QVERIFY(message.contains(path == invalid.fileName() ? "comma" : "read"));
    }

    // A valid file with an unmatched row still replaces the old labels.
    QTemporaryFile partial;
    QVERIFY(partial.open());
    QVERIFY(partial.write("Node,Label\n6,updated\nunknown,skipped\n") > 0);
    partial.close();
    message.clear();
    QVERIFY(QMetaObject::invokeMethod(&window, "loadCSV", Q_ARG(QString, partial.fileName())));
    QCOMPARE(columns->currentIndex(), 0);
    QCOMPARE(node->getCsvLine(0), QString("updated"));
    QCOMPARE(message, QString("1 row in the CSV file was skipped because its node name "
                              "did not match any node in the graph."));
}

void BandageTests::saveFailure_data()
{
    QTest::addColumn<QByteArray>("action");
    QTest::addColumn<QString>("filter");
    QTest::addColumn<QString>("filename");
    QTest::newRow("all-gfa") << QByteArray("saveEntireGraphToGfa") << QString("GFA (*.gfa)") << QString("graph.gfa");
    QTest::newRow("visible-gfa") << QByteArray("saveVisibleGraphToGfa") << QString("GFA (*.gfa)") << QString("graph.gfa");
    QTest::newRow("all-fasta") << QByteArray("saveEntireGraphToFasta") << QString("FASTA (*.fasta)") << QString("graph.fasta");
    QTest::newRow("positive-fasta") << QByteArray("saveEntireGraphToFastaOnlyPositiveNodes") << QString("FASTA (*.fasta)") << QString("graph.fasta");
    for (const QByteArray & action : {QByteArray("saveImageCurrentView"), QByteArray("saveImageEntireScene")})
    {
        QTest::newRow(action + "-png") << action << QString("PNG - white background (*.png)") << QString("graph.png");
        QTest::newRow(action + "-transparent-png") << action << QString("PNG - transparent background (*.png)") << QString("graph.png");
        QTest::newRow(action + "-jpg") << action << QString("JPEG (*.jpg)") << QString("graph.jpg");
        QTest::newRow(action + "-svg") << action << QString("SVG - white background (*.svg)") << QString("graph.svg");
        QTest::newRow(action + "-transparent-svg") << action << QString("SVG - transparent background (*.svg)") << QString("graph.svg");
    }
}

void BandageTests::saveFailure()
{
    QFETCH(QByteArray, action);
    QFETCH(QString, filter);
    QFETCH(QString, filename);
    createGlobals();
    MainWindow window;
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    QVERIFY(QMetaObject::invokeMethod(&window, "loadGraph", Q_ARG(QString, testDirectory + "test.fastg")));
    QVERIFY(QMetaObject::invokeMethod(&window, "drawGraph"));
    QTRY_VERIFY(!g_graphicsView->scene()->items().isEmpty());

    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    g_memory->rememberedPath = folder.path();
    const QString path = folder.filePath("missing/" + filename);
    g_graphicsView->setRotation(30.0);
    g_settings->positionTextNodeCentre = false;
    const QBrush background = g_graphicsView->backgroundBrush();
    QString initialFilter;
    QString initialName;
    QStringList warnings;
    QTimer respond;
    connect(&respond, &QTimer::timeout, &window, [&]()
    {
        auto *modal = QApplication::activeModalWidget();
        if (auto *picker = qobject_cast<QFileDialog *>(modal))
        {
            // Bypass the dialog's own validation to simulate a directory disappearing.
            initialFilter = picker->selectedNameFilter();
            initialName = QFileInfo(picker->selectedFiles().value(0)).fileName();
            picker->selectNameFilter(filter);
            auto *edit = picker->findChild<QLineEdit *>("fileNameEdit");
            if (!edit)
                return picker->reject();
            edit->setText(QDir::toNativeSeparators(path));
            picker->QDialog::accept();
        }
        else if (auto *box = qobject_cast<QMessageBox *>(modal))
        {
            warnings << box->text();
            box->accept();
        }
    });
    respond.start(10);

    QVERIFY(QMetaObject::invokeMethod(&window, action.constData()));
    QCOMPARE(warnings.size(), 1);
    QVERIFY(warnings.first().contains(filename));
    if (action.startsWith("saveImage"))
        QCOMPARE(initialFilter, QString("PNG - white background (*.png)"));
    QCOMPARE(g_graphicsView->getRotation(), 30.0);
    QVERIFY(!g_settings->positionTextNodeCentre);
    QCOMPARE(g_memory->rememberedPath, folder.path());
    QVERIFY(!QFile::exists(path));

    warnings.clear();
    QVERIFY(QDir(folder.path()).mkdir("missing"));
    QVERIFY(QMetaObject::invokeMethod(&window, action.constData()));
    QVERIFY(warnings.isEmpty());
    QCOMPARE(g_graphicsView->getRotation(), 30.0);
    QVERIFY(!g_settings->positionTextNodeCentre);
    QCOMPARE(g_memory->rememberedPath, QFileInfo(path).absolutePath());
    if (filename.endsWith(".gfa") || filename.endsWith(".fasta"))
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
        const QByteArray contents = file.readAll();
        if (filename.endsWith(".gfa"))
            QCOMPARE(contents.count("S\t"), 44);
        else
            QCOMPARE(contents.count('>'), action.endsWith("PositiveNodes") ? 44 : 88);
    }
    else
    {
        QCOMPARE(initialFilter, filter);
        QCOMPARE(initialName, filename);
        QCOMPARE(g_graphicsView->backgroundBrush(), background);
        QImage image;
        if (filename.endsWith(".svg"))
        {
            QSvgRenderer svg(path);
            QVERIFY(svg.isValid());
            image = QImage(svg.viewBox().size(), QImage::Format_ARGB32);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            svg.render(&painter);
        }
        else
            QVERIFY(image.load(path));
        QVERIFY(!image.isNull());
        if (filter.contains("transparent"))
            QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
        else
            QCOMPARE(image.pixelColor(0, 0), QColor(Qt::white));
    }
}

// Exercise several batches without needing a large graph or a particular font.
static void drawSvgPaths(QPainter * painter)
{
    QPainterPath path;
    for (int i = 0; i < 100; ++i)
        path.cubicTo(i, 4, i + 0.5, 9, i + 1, 0);
    path.closeSubpath();

    painter->save();
    painter->setClipRect(0, 0, 90, 90);
    painter->rotate(15);
    for (int i = 0; i < 500; ++i)
    {
        painter->translate(0, 0.1);
        painter->setPen(QPen(Qt::blue, i % 2));
        painter->drawPath(path);
        painter->fillPath(path, QColor(180, 0, 0, 80));
    }
    painter->restore();
}

void BandageTests::svgBatches()
{
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const QSize size(120, 100);
    const QRect bounds(QPoint(), size);

    // The same drawing via Qt's ordinary, single-document SVG generator.
    QBuffer reference;
    QVERIFY(reference.open(QIODevice::WriteOnly | QIODevice::Text));
    QSvgGenerator generator;
    generator.setOutputDevice(&reference);
    generator.setSize(size);
    generator.setViewBox(bounds);
    QPainter painter;
    QVERIFY(painter.begin(&generator));
    painter.fillRect(bounds, Qt::white);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    drawSvgPaths(&painter);
    QVERIFY(painter.end());

    const QString path = folder.filePath("graph.svg");
    qint64 bytesDuringRender = 0;
    const QString error = writeGraphImage(path, size, true, false, [&](QPainter * p)
    {
        drawSvgPaths(p);
        bytesDuringRender = static_cast<QSvgGenerator *>(p->device())->outputDevice()->pos();
    });
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), reference.data());
    QVERIFY(bytesDuringRender > 0);
    QVERIFY(bytesDuringRender < file.size());
}

void BandageTests::svgBatchFailure()
{
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    QFile file(folder.filePath("graph.svg"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write("original"), 8);
    file.close();

    // Gradients add document-local definitions that cannot be safely spliced
    // into an SVG whose header has already been written.
    const QString error = writeGraphImage(file.fileName(), QSize(120, 100), true, false, [](QPainter * p)
    {
        drawSvgPaths(p);
        QLinearGradient gradient(0, 0, 100, 100);
        gradient.setColorAt(0, Qt::red);
        gradient.setColorAt(1, Qt::blue);
        p->fillRect(0, 0, 100, 100, gradient);
    });
    QVERIFY(!error.isEmpty());
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("original"));
    QCOMPARE(QDir(folder.path()).entryList(QDir::Files | QDir::Hidden), QStringList{"graph.svg"});
}

void BandageTests::svgBatchShortWrite()
{
    // The first batch succeeds. A short write on the second must stop
    // further output and propagate through QPainter::end().
    class ShortWriteBuffer : public QBuffer
    {
    public:
        int writes = 0;
        qint64 writeData(const char * data, qint64 length) override
        {
            ++writes;
            return QBuffer::writeData(data, writes == 2 ? length - 1 : length);
        }
    } buffer;
    QVERIFY(buffer.open(QIODevice::WriteOnly));
    BatchedSvgGenerator generator;
    generator.setOutputDevice(&buffer);
    generator.setSize(QSize(120, 100));
    QPainter painter;
    QVERIFY(painter.begin(&generator));
    drawSvgPaths(&painter);
    QVERIFY(!painter.end());
    QCOMPARE(buffer.writes, 2);
}

void BandageTests::imageSizeLimits_data()
{
    QTest::addColumn<QSize>("size");
    QTest::addColumn<double>("scale");
    QTest::addColumn<bool>("svg");
    QTest::addColumn<bool>("expectQuestion");
    QTest::newRow("too wide") << QSize(32768, 100) << 1.0 << false << false;
    QTest::newRow("decline large image") << QSize(8000, 7000) << 1.0 << false << true;
    QTest::newRow("zero height") << QSize(1000, 100) << 0.001 << false << false;
    QTest::newRow("zero width SVG") << QSize(100, 1000) << 0.001 << true << false;
}

void BandageTests::imageSizeLimits()
{
    QFETCH(QSize, size);
    QFETCH(double, scale);
    QFETCH(bool, svg);
    QFETCH(bool, expectQuestion);
    createGlobals();
    MainWindow window;
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    QVERIFY(QMetaObject::invokeMethod(&window, "loadGraph", Q_ARG(QString, testDirectory + "test.fastg")));
    QVERIFY(QMetaObject::invokeMethod(&window, "drawGraph"));
    QTRY_VERIFY(!g_graphicsView->scene()->items().isEmpty());

    // Exercise the size checks without allocating a large image.
    QScopedValueRollback<double> zoom(g_absoluteZoom, scale);
    g_graphicsView->scene()->setSceneRect(QRectF(QPointF(), size));
    g_graphicsView->setRotation(30.0);
    g_settings->positionTextNodeCentre = false;
    const QTransform transform = g_graphicsView->transform();
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    g_memory->rememberedPath = folder.path();

    QString message;
    bool declined = false;
    bool unchangedDuringPrompt = false;
    QTimer respond;
    connect(&respond, &QTimer::timeout, &window, [&]()
    {
        auto *modal = QApplication::activeModalWidget();
        if (auto *picker = qobject_cast<QFileDialog *>(modal))
        {
            if (svg)
            {
                picker->selectNameFilter("SVG - white background (*.svg)");
                picker->selectFile("graph.svg");
            }
            picker->QDialog::accept();
        }
        else if (auto *box = qobject_cast<QMessageBox *>(modal))
        {
            message = box->text();
            unchangedDuringPrompt = g_graphicsView->transform() == transform &&
                                    !g_settings->positionTextNodeCentre;
            if (auto *no = box->button(QMessageBox::No))
            {
                declined = true;
                no->click();
            }
            else
                box->accept();
        }
    });
    respond.start(10);
    QVERIFY(QMetaObject::invokeMethod(&window, "saveImageEntireScene"));
    const QSize pixels = scale * size;
    QVERIFY(message.contains(QString("%1x%2").arg(pixels.width()).arg(pixels.height())));
    if (pixels.isEmpty())
        QVERIFY(message.contains("zoom in", Qt::CaseInsensitive));
    QCOMPARE(declined, expectQuestion);
    QVERIFY(QDir(folder.path()).isEmpty());
    QCOMPARE(g_graphicsView->getRotation(), 30.0);
    QVERIFY(!g_settings->positionTextNodeCentre);
    QCOMPARE(g_graphicsView->transform(), transform);
    QVERIFY(unchangedDuringPrompt);
}

void BandageTests::nodeWidthAndZoom()
{
    createGlobals();
    QTemporaryFile graph(QDir::tempPath() + "/XXXXXX.gfa");
    QVERIFY(graph.open());
    graph.write("S\t1\t*\tLN:i:12000000\n");
    graph.close();
    // A long straight node spans several viewports even at minimum zoom.
    g_settings->nodeLengthMode = MANUAL_NODE_LENGTH;
    g_settings->manualNodeLengthPerMegabase = 200000;
    g_settings->nodeSegmentLength = 1000;
    g_settings->averageNodeWidth = 10000;
    MainWindow window;
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    window.resize(1200, 800);
    window.show();
    auto *width = window.findChild<QDoubleSpinBox *>("nodeWidthSpinBox");
    auto *zoom = window.findChild<QDoubleSpinBox *>("zoomSpinBox");
    QVERIFY(width && zoom);
    QCOMPARE(width->minimum(), 0.5);
    QCOMPARE(width->maximum(), 10000.0);
    QCOMPARE(width->value(), 10000.0);
    QCOMPARE(zoom->minimum(), 0.1);
    QCOMPARE(zoom->maximum(), 10000.0);
    QVERIFY(QMetaObject::invokeMethod(&window, "loadGraph", Q_ARG(QString, graph.fileName())));
    QVERIFY(QMetaObject::invokeMethod(&window, "drawGraph"));
    auto *scene = g_graphicsView->scene();
    QTRY_COMPARE(scene->items().size(), 1);
    QCOMPARE(zoom->value(), 20.0);
    zoom->setValue(0.1);
    QCOMPARE(g_absoluteZoom, 0.001);
    QCOMPARE(zoom->singleStep(), 0.01);
    zoom->stepUp();
    QCOMPARE(zoom->value(), 0.11);
    QCOMPARE(g_absoluteZoom, 0.0011);
    zoom->stepDown();
    QTest::keyClick(g_graphicsView, Qt::Key_Minus);
    QCOMPARE(g_absoluteZoom, 0.001);
    QCOMPARE(g_graphicsView->transform().m11(), 0.001);

    auto *item = scene->items().first();
    const QPointF centre = item->boundingRect().center();
    g_graphicsView->centerOn(centre);
    auto *scroll = g_graphicsView->horizontalScrollBar();
    const int before = scroll->value();
    QTest::keyClick(g_graphicsView, Qt::Key_Right);
    QVERIFY(scroll->value() > before);
    QTest::mouseClick(g_graphicsView->viewport(), Qt::LeftButton, Qt::NoModifier,
                      g_graphicsView->mapFromScene(centre));
    QVERIFY(item->isSelected());
}

void BandageTests::zoomToSelection()
{
    createGlobals();
    QTemporaryFile graph(QDir::tempPath() + "/XXXXXX.gfa");
    QVERIFY(graph.open());
    graph.write("S\t1\t*\tLN:i:1000\n");
    graph.close();
    MainWindow window;
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    window.resize(1200, 800);
    window.show();
    QVERIFY(QMetaObject::invokeMethod(&window, "loadGraph", Q_ARG(QString, graph.fileName())));
    QVERIFY(QMetaObject::invokeMethod(&window, "drawGraph"));
    auto *scene = g_graphicsView->scene();
    QTRY_COMPARE(scene->items().size(), 1);
    auto *width = window.findChild<QDoubleSpinBox *>("nodeWidthSpinBox");
    auto *zoom = window.findChild<QDoubleSpinBox *>("zoomSpinBox");
    QVERIFY(width && zoom);
    const QRectF original = scene->sceneRect();
    width->setValue(10000);
    QVERIFY(scene->sceneRect().contains(scene->itemsBoundingRect()));
    QVERIFY(scene->sceneRect().height() > 10000);
    width->setValue(5);
    QCOMPARE(scene->sceneRect(), original);

    // Keyboard zoom has more precision than the displayed percentage.
    scene->items().first()->setSelected(true);
    zoom->setValue(0.1);
    QTest::keyClick(g_graphicsView, Qt::Key_Plus);
    QCOMPARE(zoom->value(), 0.11);
    QVERIFY(QMetaObject::invokeMethod(&window, "zoomToSelection"));
    QVERIFY(g_absoluteZoom > 0.2 && g_absoluteZoom < 10.0);
    QCOMPARE(g_absoluteZoom, g_graphicsView->transform().m11());
    QVERIFY(qAbs(zoom->value() - g_absoluteZoom * 100) <= 0.005);
    QVERIFY(zoom->singleStep() > 0.1);
    zoom->setValue(100);
    QCOMPARE(g_graphicsView->transform().m11(), 1.0);

    // At a quarter turn m11 is zero, but the zoom must remain usable.
    g_graphicsView->setRotation(90.0);
    QVERIFY(QMetaObject::invokeMethod(&window, "zoomToSelection"));
    QVERIFY(g_absoluteZoom > 0.2 && g_absoluteZoom < 10.0);
    QCOMPARE(g_absoluteZoom, g_graphicsView->transform().m12());
    QVERIFY(qAbs(zoom->value() - g_absoluteZoom * 100) <= 0.005);
}

void BandageTests::blastTempDirectory()
{
    QTemporaryDir parent;
    QVERIFY(parent.isValid());
    QFile sentinel(parent.filePath("keep.txt"));
    QVERIFY(sentinel.open(QIODevice::WriteOnly));
    sentinel.close();

    QString directory;
    {
        BlastSearch search;
        // A regular file cannot be used as the parent directory.
        QVERIFY(!search.createTempDirectory(sentinel.fileName()));
        QVERIFY(search.tempFilePath("all_nodes.fasta").isEmpty());
        search.cleanUp();
        QVERIFY(sentinel.exists());

        QVERIFY(search.createTempDirectory(QDir::toNativeSeparators(parent.path())));
        QFile file(search.tempFilePath("all_nodes.fasta"));
        directory = QFileInfo(file).absolutePath();
        if (!parent.path().contains(' ') && !parent.path().contains('\\'))
            QCOMPARE(QFileInfo(directory).absolutePath(), parent.path());
        QVERIFY(!directory.contains(' ') && !directory.contains('\\'));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        search.cleanUp();
        QVERIFY(!file.exists());
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
    }
    QVERIFY(!QDir(directory).exists());
    QVERIFY(sentinel.exists());
}

//Use copies of the test executable as stand-ins, including on Windows.
static QString programPath(const QTemporaryDir &directory, QString name)
{
#ifdef Q_OS_WIN
    name += ".exe";
#endif
    return directory.filePath(name);
}

void BandageTests::queryFileValidation()
{
    createGlobals();
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    QFile file(folder.filePath("queries"));
    auto &queries = g_blastSearch->m_blastQueries;
    QVERIFY(g_blastSearch->loadBlastQueriesFromFastaFile(file.fileName()).contains(file.fileName()));

    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("\n \n@first description\nACGT\n+\n!!!!\n@second\nACT\n+\n!!!\n");
    file.close();
    QCOMPARE(g_blastSearch->loadBlastQueriesFromFastaFile(file.fileName()), QString());
    QCOMPARE(queries.getQueryCount(), 2);
    QCOMPARE(queries.m_queries.front()->getName(), QString("first"));

    // The whole import must fail even if only the last record is incomplete.
    for (const char *input : {"", "  \n", "unrecognised\n", ">\nACGT\n", ">ok\nACGT\n>empty\n",
                              "@short\nACGT\n", "@ok\nACGT\n+\n!!!!\n@short\nACGT\n+\n!!!\n",
                              "@bad\nACGT\n-\n!!!!\n"})
    {
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(input);
        file.close();
        const QString error = g_blastSearch->loadBlastQueriesFromFastaFile(file.fileName());
        QVERIFY2(error.contains(file.fileName()), input);
        QCOMPARE(queries.getQueryCount(), 2);
    }
}

// Block each temporary filename with a directory, even when running as root.
void BandageTests::blastTempFileFailures()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QTemporaryDir tools;
    QVERIFY(tools.isValid());
    const QString program = programPath(tools, "makeblastdb");
    QVERIFY(QFile::copy(QCoreApplication::applicationFilePath(), program));
    const QString marker = program + ".ran";

    const QString database = g_blastSearch->tempFilePath("all_nodes.fasta");
    QVERIFY(QDir().mkdir(database));
    BuildBlastDatabaseWorker build(program);
    build.buildBlastDatabase();
    QVERIFY2(build.m_error.contains(database), qPrintable(build.m_error));
    QVERIFY(!QFile::exists(marker));
    QVERIFY(!g_blastSearch->m_databaseReady);
    QVERIFY(QDir().rmdir(database));
    build.buildBlastDatabase();
    QCOMPARE(build.m_error, QString());
    QVERIFY(QFile::remove(marker));

    for (QString name : {"nucl_queries.fasta", "prot_queries.fasta"})
    {
        const QString path = g_blastSearch->tempFilePath(name);
        QVERIFY(QDir().mkdir(path));
        auto &queries = g_blastSearch->m_blastQueries;
        queries.clearAllQueries();
        queries.addQuery(new BlastQuery("test", name.startsWith("nucl") ? "ACGT" : "PEPTIDE"));
        RunBlastSearchWorker search(program, program, "");
        search.runBlastSearch();
        QVERIFY2(search.m_error.contains(path), qPrintable(search.m_error));
        QVERIFY(!QFile::exists(marker));
        QVERIFY(QDir().rmdir(path));
        RunBlastSearchWorker retry(program, program, "");
        retry.runBlastSearch();
        QCOMPARE(retry.m_error, QString());
        QVERIFY(QFile::remove(marker));
    }
}

void BandageTests::blastProgramDiscovery()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";

    QTemporaryDir first(QDir::tempPath() + "/BLAST  tools-XXXXXX");
    QTemporaryDir second;
    QVERIFY(first.isValid() && second.isValid());
    for (const auto *directory : {&first, &second})
        for (QString name : {"makeblastdb", "blastn", "tblastn"})
            QVERIFY(QFile::copy(QCoreApplication::applicationFilePath(), programPath(*directory, name)));

    const QByteArray path = qgetenv("PATH");
    auto restorePath = qScopeGuard([path]() {qputenv("PATH", path);});
    //Discovery itself works without any system utilities on PATH. Restore
    //the system entries for launches so Windows can load the Qt DLLs.
    qputenv("PATH", second.path().toLocal8Bit());
    QCOMPARE(BlastPrograms().makeblastdb, programPath(second, "makeblastdb"));

    const QStringList paths = {first.path(), second.path(), QString::fromLocal8Bit(path)};
    qputenv("PATH", paths.join(QDir::listSeparator()).toLocal8Bit());

    const BlastPrograms programs;
    QCOMPARE(programs.makeblastdb, programPath(first, "makeblastdb"));
    QCOMPARE(programs.blastn, programPath(first, "blastn"));
    QCOMPARE(programs.tblastn, programPath(first, "tblastn"));
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    QVERIFY(QFile::exists(programPath(first, "makeblastdb") + ".ran"));
    QVERIFY(QFile::exists(programPath(first, "blastn") + ".ran"));
    QVERIFY(!QFile::exists(programPath(first, "tblastn") + ".ran"));
    QVERIFY(!QFile::exists(programPath(second, "blastn") + ".ran"));
}

void BandageTests::blastMissingPrograms()
{
    createGlobals();
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    //An explicit folder must never fall through to the real installation.
    const BlastPrograms empty(folder.path());
    QVERIFY(empty.makeblastdb.isEmpty() && empty.blastn.isEmpty() && empty.tblastn.isEmpty());

    BlastQueries &queries = g_blastSearch->m_blastQueries;
    queries.addQuery(new BlastQuery("protein", "PEPTIDE"));
    QCOMPARE(empty.missingSearchTool(queries), QString("tblastn"));
    QVERIFY(QFile::copy(QCoreApplication::applicationFilePath(), programPath(folder, "tblastn")));
    const BlastPrograms proteinOnly(folder.path());
    QCOMPARE(proteinOnly.missingSearchTool(queries), QString());
    queries.addQuery(new BlastQuery("nucleotide", "ACGT"));
    QCOMPARE(proteinOnly.missingSearchTool(queries), QString("blastn"));
    QVERIFY(QFile::copy(QCoreApplication::applicationFilePath(), programPath(folder, "blastn")));
    QCOMPARE(BlastPrograms(folder.path()).missingSearchTool(queries), QString());
}

#ifdef Q_OS_UNIX
void BandageTests::blastShellDiscovery()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QTemporaryDir tools(QDir::tempPath() + "/shell  tools-XXXXXX");
    QVERIFY(tools.isValid());
    for (QString name : {"makeblastdb", "blastn"})
        QVERIFY(QFile::copy(QCoreApplication::applicationFilePath(), tools.filePath(name)));

    //Simulate a shell that prints a greeting and configures a custom PATH.
    //Run the actual command sent to it, without sourcing any real profiles.
    QFile shell(tools.filePath("shell"));
    QVERIFY(shell.open(QFile::WriteOnly));
    shell.write(R"(#!/bin/sh
[ "$1" = "-ilc" ] || exit 1
echo welcome
echo started >> "$0.log"
export PATH="./relative:${0%/*}:/usr/bin"
exec /bin/sh -c "$2"
)");
    shell.close();
    QVERIFY(shell.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));

    const QByteArray oldShell = qgetenv("SHELL");
    const QByteArray oldPath = qgetenv("PATH");
    auto restoreEnvironment = qScopeGuard([&]()
    {
        if (oldShell.isNull())
            qunsetenv("SHELL");
        else
            qputenv("SHELL", oldShell);
        qputenv("PATH", oldPath);
    });
    qputenv("SHELL", QFile::encodeName(shell.fileName()));
    qputenv("PATH", QFile::encodeName(tools.path()));

    BlastSearchDialog dialog;
    auto *build = dialog.findChild<QPushButton *>("buildBlastDatabaseButton");
    QVERIFY(build);
    build->click();
    QTRY_VERIFY_WITH_TIMEOUT(!dialog.findChild<MyProgressDialog *>(), 10000);
    QVERIFY(!g_memory->blastShellPath.has_value());
    QVERIFY(QFile::exists(tools.filePath("makeblastdb.ran")));

    g_blastSearch->cleanUp();
    QVERIFY(QFile::remove(tools.filePath("makeblastdb.ran")));
    qputenv("PATH", "/nonexistent");
    QTimer dismiss;
    connect(&dismiss, &QTimer::timeout, this, []()
    {
        if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
            box->reject();
    });
    dismiss.start(10);

    //Cancelling a slow shell must stop the operation and allow another try.
    QFile slow(tools.filePath("slow"));
    QVERIFY(slow.open(QFile::WriteOnly));
    slow.write("#!/bin/sh\nexec /bin/sleep 15\n");
    slow.close();
    QVERIFY(slow.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    qputenv("SHELL", QFile::encodeName(slow.fileName()));
    {
        BlastSearchDialog cancelled;
        QTimer::singleShot(300, &cancelled, [&]()
        {
            if (auto *progress = cancelled.findChild<MyProgressDialog *>())
                QTest::keyClick(progress, Qt::Key_Escape);
        });
        cancelled.findChild<QPushButton *>("buildBlastDatabaseButton")->click();
        QVERIFY(!g_memory->blastShellPath.has_value());
        QVERIFY(!QFile::exists(g_blastSearch->tempFilePath("all_nodes.fasta")));
    }

    //Now only the shell knows about the tools. Build and search must
    //share a single lookup, without changing the application's own PATH.
    qputenv("SHELL", QFile::encodeName(shell.fileName()));
    BlastSearchDialog automatic(nullptr, testDirectory + "test_query_paths.fasta");
    QVERIFY(g_memory->blastShellPath.has_value());
    QCOMPARE(*g_memory->blastShellPath, QStringList({tools.path(), "/usr/bin"}));
    QCOMPARE(qgetenv("PATH"), QByteArray("/nonexistent"));
    QVERIFY(QFile::exists(tools.filePath("makeblastdb.ran")));
    QVERIFY(QFile::exists(tools.filePath("blastn.ran")));
    QFile log(shell.fileName() + ".log");
    QVERIFY(log.open(QIODevice::ReadOnly));
    QCOMPARE(log.readAll(), QByteArray("started\n"));
}
#endif

void BandageTests::blastLocateMissingTool()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";

    //A previously selected folder no longer contains blastn. The CLI must
    //ignore that choice, giving us real results to preserve on cancellation.
    QTemporaryDir missing, replacement;
    QVERIFY(missing.isValid() && replacement.isValid());
    g_memory->blastDirectory = missing.path();
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    const int hits = g_blastSearch->m_allHits.size();
    QVERIFY(hits > 0);
    QVERIFY(QFile::copy(QCoreApplication::applicationFilePath(), programPath(replacement, "blastn")));

    BlastSearchDialog dialog;
    auto *run = dialog.findChild<QPushButton *>("runBlastSearchButton");
    QVERIFY(run && run->isEnabled());
    QString warning;
    bool locate = false;
    bool choosing = false;
    QTimer respond;
    connect(&respond, &QTimer::timeout, this, [&]()
    {
        auto *modal = QApplication::activeModalWidget();
        if (auto *box = qobject_cast<QMessageBox *>(modal))
        {
            if (box->text().contains("blastn"))
                warning = box->text();
            for (auto *button : box->buttons())
            {
                if (locate && button->text().contains("Locate BLAST+"))
                {
                    locate = false;
                    button->click();
                    return;
                }
            }
            box->reject();
        }
        else if (auto *picker = qobject_cast<QFileDialog *>(modal))
        {
            if (choosing)
                return;
            choosing = true;
            picker->setDirectory(replacement.path());
            QTimer::singleShot(100, picker, [picker]() { QMetaObject::invokeMethod(picker, "accept"); });
            QTimer::singleShot(3000, picker, &QDialog::reject);
        }
    });
    respond.start(10);

    run->click();
    QVERIFY(warning.contains(QDir::toNativeSeparators(missing.path())));
    QCOMPARE(g_memory->blastDirectory, missing.path());
    QCOMPARE(g_blastSearch->m_allHits.size(), hits);
    auto *table = dialog.findChild<QTableWidget *>("blastHitsTableWidget");
    QVERIFY(table && table->isEnabled());
    QVERIFY(run->isEnabled());

    //Only blastn is required for the loaded queries.
    locate = true;
    run->click();
    QTRY_VERIFY_WITH_TIMEOUT(run->isEnabled(), 10000);
    QVERIFY(QFile::exists(programPath(replacement, "blastn") + ".ran"));
    g_memory->clearGraphSpecificMemory();
    QCOMPARE(g_memory->blastDirectory, replacement.path());
}

void BandageTests::blastProgramLaunchFailure()
{
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const QString path = programPath(folder, "makeblastdb");
    QVERIFY(QFile::copy(QCoreApplication::applicationFilePath(), path));
    const BlastPrograms programs(folder.path());
    QCOMPARE(programs.makeblastdb, path);
    QVERIFY(QFile::remove(path));
    QProcess process;
    const std::atomic<bool> cancelled{false};
    const QString message = BlastPrograms::run(process, programs.makeblastdb, {}, cancelled);
    QVERIFY2(message.contains("Could not start"), qPrintable(message));
    QVERIFY(message.contains(QDir::toNativeSeparators(path)));
}

void BandageTests::blastSearch_data()
{
    QTest::addColumn<QString>("parentName");
    QTest::newRow("ordinary") << QString("ordinary");
    QTest::newRow("spaces") << QString("Student Van Doe");
#ifdef Q_OS_UNIX
    QTest::newRow("backslash") << QString("STUDENT\\janedoe");
#endif
}

void BandageTests::blastSearch()
{
    QFETCH(QString, parentName);
    QTemporaryDir parent(QDir::temp().filePath(parentName + "-XXXXXX"));
    QVERIFY(parent.isValid());
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));
    g_settings->blastQueryFilename = testDirectory + "test_queries1.fasta";
    QVERIFY(g_blastSearch->createTempDirectory(parent.path()));
    const QString directory = QFileInfo(g_blastSearch->tempFilePath("all_nodes.fasta")).absolutePath();

    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());

    BlastQuery * exact = g_blastSearch->m_blastQueries.getQueryFromName("test_query_exact");
    BlastQuery * one_mismatch = g_blastSearch->m_blastQueries.getQueryFromName("test_query_one_mismatch");
    BlastQuery * one_insertion = g_blastSearch->m_blastQueries.getQueryFromName("test_query_one_insertion");
    BlastQuery * one_deletion = g_blastSearch->m_blastQueries.getQueryFromName("test_query_one_deletion");

    QVERIFY(exact && one_mismatch && one_insertion && one_deletion);
    QVERIFY(!exact->getHits().isEmpty() && !one_mismatch->getHits().isEmpty());
    QVERIFY(!one_insertion->getHits().isEmpty() && !one_deletion->getHits().isEmpty());
    QCOMPARE(exact->getLength(), 100);
    QCOMPARE(one_mismatch->getLength(), 100);
    QCOMPARE(one_insertion->getLength(), 101);
    QCOMPARE(one_deletion->getLength(), 99);

    QSharedPointer<BlastHit> exactHit = exact->getHits().at(0);
    QSharedPointer<BlastHit> one_mismatchHit = one_mismatch->getHits().at(0);
    QSharedPointer<BlastHit> one_insertionHit = one_insertion->getHits().at(0);
    QSharedPointer<BlastHit> one_deletionHit = one_deletion->getHits().at(0);

    QCOMPARE(exactHit->m_numberMismatches, 0);
    QCOMPARE(exactHit->m_numberGapOpens, 0);
    QCOMPARE(one_mismatchHit->m_numberMismatches, 1);
    QCOMPARE(one_mismatchHit->m_numberGapOpens, 0);
    QCOMPARE(one_insertionHit->m_numberMismatches, 0);
    QCOMPARE(one_insertionHit->m_numberGapOpens, 1);
    QCOMPARE(one_deletionHit->m_numberMismatches, 0);
    QCOMPARE(one_deletionHit->m_numberGapOpens, 1);

    QCOMPARE(exactHit->m_percentIdentity < 100.0, false);
    QCOMPARE(one_mismatchHit->m_percentIdentity < 100.0, true);
    QCOMPARE(one_insertionHit->m_percentIdentity < 100.0, true);
    QCOMPARE(one_deletionHit->m_percentIdentity < 100.0, true);
    g_blastSearch.reset();
    QVERIFY(!QDir(directory).exists());
    QVERIFY(QDir(parent.path()).exists());
}



void BandageTests::blastTableColours()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));
    g_settings->blastQueryFilename = testDirectory + "test_queries1.fasta";
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());

    BlastSearchDialog dialog;
    auto * queries = dialog.findChild<QTableWidget *>("blastQueriesTableWidget");
    auto * hits = dialog.findChild<QTableWidget *>("blastHitsTableWidget");
    QVERIFY(queries && hits && queries->rowCount() && hits->rowCount());
    QVERIFY(queries->cellWidget(0, 1));
    auto * show = queries->cellWidget(0, 1)->findChild<QCheckBox *>();
    QVERIFY(show && show->isChecked());

    // The tables can be sorted independently. Find a hit for the first query.
    int row = 0;
    while (row < hits->rowCount() && hits->item(row, 1)->text() != queries->item(0, 2)->text())
        ++row;
    QVERIFY(row < hits->rowCount());

    // An unset foreground lets Qt follow the current light or dark palette.
    for (bool shown : {true, false, true})
    {
        show->setChecked(shown);
        for (int column = 2; column < queries->columnCount(); ++column)
            QCOMPARE(queries->item(0, column)->foreground().style() == Qt::NoBrush, shown);
        for (int column = 1; column < hits->columnCount(); ++column)
            QCOMPARE(hits->item(row, column)->foreground().style() == Qt::NoBrush, shown);
    }
}

//After a failed search, the dialog's tables, the query paths and the stored
//hits should all agree that there are no results.
void BandageTests::blastFailedSearch()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";
    g_settings->blastEValueFilter.on = true;
    g_settings->blastEValueFilter = SciNot(1.0, -5);
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());

    BlastQueries & blastQueries = g_blastSearch->m_blastQueries;
    const int hitCount = g_blastSearch->m_allHits.size();
    const int pathCount = blastQueries.getQueryPathCount();
    QVERIFY(hitCount > 0);
    QVERIFY(pathCount > 0);

    BlastSearchDialog dialog;
    auto * queries = dialog.findChild<QTableWidget *>("blastQueriesTableWidget");
    auto * hits = dialog.findChild<QTableWidget *>("blastHitsTableWidget");
    auto * parameters = dialog.findChild<QLineEdit *>("parametersLineEdit");
    auto * run = dialog.findChild<QPushButton *>("runBlastSearchButton");
    QVERIFY(queries && hits && parameters && run);

    //The name, hits, query cover and paths shown for each query.
    auto shownResults = [queries]()
    {
        QStringList rows;
        for (int row = 0; row < queries->rowCount(); ++row)
        {
            auto * paths = qobject_cast<QPushButton *>(queries->cellWidget(row, 7));
            rows << QStringList({queries->item(row, 2)->text(), queries->item(row, 5)->text(),
                                 queries->item(row, 6)->text(),
                                 paths ? paths->text() : queries->item(row, 7)->text()}).join("|");
        }
        rows.sort();
        return rows;
    };

    const QStringList resultsBefore = shownResults();
    QStringList noResults;
    for (BlastQuery * query : blastQueries.m_queries)
        noResults << query->getName() + "|-|-|-";
    noResults.sort();
    QCOMPARE(hits->rowCount(), hitCount);
    QVERIFY(resultsBefore != noResults);

    //Dismiss the error message, noting what the table behind it shows.
    QString errorMessage;
    QStringList resultsBehindMessage;
    QTimer dismissMessages;
    connect(&dismissMessages, &QTimer::timeout, &dialog, [&]()
    {
        if (auto * message = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
        {
            errorMessage = message->text();
            resultsBehindMessage = shownResults();
            message->accept();
        }
    });
    dismissMessages.start(10);

    parameters->setText("-not_a_blast_option");
    run->click();
    QTRY_VERIFY_WITH_TIMEOUT(run->isEnabled(), 30000);
    QVERIFY2(errorMessage.contains("blastn") && errorMessage.contains("exited with code"), qPrintable(errorMessage));

    QCOMPARE(g_blastSearch->m_allHits.size(), 0);
    QCOMPARE(hits->rowCount(), 0);
    QCOMPARE(blastQueries.getQueryPathCount(), 0);
    QCOMPARE(resultsBehindMessage, noResults);
    QCOMPARE(shownResults(), noResults);

    //A successful retry should preserve spaces inside a quoted filename.
    errorMessage.clear();
    QTemporaryDir output;
    QVERIFY(output.isValid());
    const QString filename = output.filePath("search  strategy.txt");
    const QString options = "-export_search_strategy \"" + filename + "\"";
    parameters->setText(options);
    run->click();
    QTRY_VERIFY_WITH_TIMEOUT(run->isEnabled(), 30000);
    QCOMPARE(errorMessage, QString());
    QVERIFY(QFileInfo(filename).size() > 0);
    QCOMPARE(g_settings->blastSearchParameters, options);
    QCOMPARE(g_blastSearch->m_allHits.size(), hitCount);
    QCOMPARE(hits->rowCount(), hitCount);
    QCOMPARE(blastQueries.getQueryPathCount(), pathCount);
    QCOMPARE(shownResults(), resultsBefore);
}

//Quitting Bandage destroys the BLAST dialog, even if a search is running. This
//should stop the search instead of leaving it running without Bandage.
void BandageTests::blastDialogClosedDuringSearch()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());

    QScopedPointer<BlastSearchDialog> dialog(new BlastSearchDialog());
    auto * parameters = dialog->findChild<QLineEdit *>("parametersLineEdit");
    auto * run = dialog->findChild<QPushButton *>("runBlastSearchButton");
    QVERIFY(parameters && run);

    //These parameters make the search take much longer than this test.  BLAST
    //creates its output file when it starts.
    const QString output = g_blastSearch->tempFilePath("slow_search_output");
    parameters->setText("-word_size 4 -evalue 1000000 -dust no -out " + output);
    run->click();
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(output), 10000);

    QElapsedTimer timer;
    timer.start();
    dialog.reset();
    QVERIFY(timer.elapsed() < 5000);
    QVERIFY(g_blastSearch->m_allHits.isEmpty());
}

//The user might cancel before a worker has started its BLAST program.
void BandageTests::blastCancelledBeforeStart()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    g_blastSearch->clearBlastHits();

    BlastPrograms programs;
    programs.checkStandardLocations();
    BuildBlastDatabaseWorker cancelledBuild(programs.makeblastdb);
    g_blastSearch->m_cancelBuildBlastDatabase = true;
    cancelledBuild.buildBlastDatabase();
    QCOMPARE(cancelledBuild.m_error, QString("Build cancelled."));
    QVERIFY(!QFile::exists(g_blastSearch->tempFilePath("all_nodes.fasta")));

    RunBlastSearchWorker cancelledSearch(programs.blastn, programs.tblastn, "");
    g_blastSearch->m_cancelRunBlastSearch = true;
    cancelledSearch.runBlastSearch();
    QCOMPARE(cancelledSearch.m_error, QString("BLAST search cancelled."));
    QVERIFY(g_blastSearch->m_allHits.isEmpty());

    //Cancelling should not affect the next build or search.
    BuildBlastDatabaseWorker build(programs.makeblastdb);
    build.buildBlastDatabase();
    QCOMPARE(build.m_error, QString());
    RunBlastSearchWorker search(programs.blastn, programs.tblastn, "");
    search.runBlastSearch();
    QCOMPARE(search.m_error, QString());
    QVERIFY(!g_blastSearch->m_allHits.isEmpty());
}

//Cancel using the progress dialog's button while a BLAST program is running.
//This uses slow dummy programs so the timing is predictable.
void BandageTests::blastCancelledWhileRunning()
{
#ifdef Q_OS_WIN32
    QSKIP("The dummy BLAST programs are shell scripts");
#endif
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));

    QTemporaryDir programs;
    QVERIFY(programs.isValid());
    const QString started = programs.filePath("started");
    auto addProgram = [&programs](QString name, QByteArray script)
    {
        QFile file(programs.filePath(name));
        return file.open(QIODevice::WriteOnly) && file.write("#!/bin/sh\n" + script + "\n") > 0 &&
                file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    };
    const QByteArray directory = QFile::encodeName(programs.path());
    for (QString name : {"makeblastdb", "blastn", "tblastn"})
        QVERIFY(addProgram(name, "touch '" + directory + "/started'\nexec sleep 60"));

    const QByteArray path = qgetenv("PATH");
    auto restorePath = qScopeGuard([path]() {qputenv("PATH", path);});

    BlastSearchDialog dialog;
    QString message;
    QTimer dismissMessages;
    connect(&dismissMessages, &QTimer::timeout, &dialog, [&message]()
    {
        if (auto * box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
        {
            message = box->text();
            box->accept();
        }
    });
    dismissMessages.start(10);

    //Start a build or search with the dummy programs, cancel it and return the
    //message shown to the user.
    auto cancelledMessage = [&](const char * slot) -> QString
    {
        message.clear();
        QFile::remove(started);
        qputenv("PATH", directory + ":" + path);
        QMetaObject::invokeMethod(&dialog, slot);
        qputenv("PATH", path);

        if (!QTest::qWaitFor([&]() {return QFile::exists(started);}, 10000))
            return "not started";
        dialog.findChild<MyProgressDialog *>()->findChild<QPushButton *>("cancelButton")->click();
        if (!QTest::qWaitFor([&]() {return !message.isEmpty() && dialog.findChild<MyProgressDialog *>() == 0;}, 5000))
            return "not cancelled";
        return message;
    };

    auto * build = dialog.findChild<QPushButton *>("buildBlastDatabaseButton");
    auto * run = dialog.findChild<QPushButton *>("runBlastSearchButton");
    QVERIFY(build && run);

    QCOMPARE(cancelledMessage("buildBlastDatabaseInThread"), QString("Build cancelled."));
    QVERIFY(build->isEnabled());
    build->click();
    QTRY_VERIFY_WITH_TIMEOUT(dialog.findChild<MyProgressDialog *>() == 0, 30000);
    QVERIFY(!build->isEnabled());

    g_blastSearch->loadBlastQueriesFromFastaFile(testDirectory + "test_query_paths.fasta");
    QCOMPARE(cancelledMessage("runBlastSearchesInThread"), QString("BLAST search cancelled."));
    QVERIFY(g_blastSearch->m_allHits.isEmpty());
    QVERIFY(run->isEnabled());
    message.clear();
    run->click();
    QTRY_VERIFY_WITH_TIMEOUT(dialog.findChild<MyProgressDialog *>() == 0, 30000);
    QCOMPARE(message, QString());
    QVERIFY(!g_blastSearch->m_allHits.isEmpty());
}

//Once BLAST has finished, Bandage still has to process the hits and find query
//paths.  Both steps should stop if the user cancels.
void BandageTests::blastCancelledAfterRunning()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    QVERIFY(g_blastSearch->m_blastQueries.getQueryPathCount() > 0);

    g_blastSearch->m_cancelRunBlastSearch = true;
    g_blastSearch->findQueryPaths();
    QCOMPARE(g_blastSearch->m_blastQueries.getQueryPathCount(), 0);

    const QString blastOutput = g_blastSearch->m_blastOutput;
    QVERIFY(!blastOutput.isEmpty());
    g_blastSearch->clearBlastHits();
    g_blastSearch->m_blastOutput = blastOutput;
    g_blastSearch->buildHitsFromBlastOutput();
    QVERIFY(g_blastSearch->m_allHits.isEmpty());

    //The next search should work as normal.
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    QVERIFY(g_blastSearch->m_blastQueries.getQueryPathCount() > 0);
}

//Progress dialogs opened from a tool window, such as the BLAST search dialog,
//should belong to that window so they appear on top of it.
void BandageTests::progressDialogParent()
{
    QWidget mainWindow;
    mainWindow.show();
    QDialog toolDialog(&mainWindow);
    toolDialog.setWindowFlags(toolDialog.windowFlags() | Qt::Tool);
    toolDialog.show();

    for (QWidget * parent : {static_cast<QWidget *>(&toolDialog), &mainWindow})
    {
        MyProgressDialog progress(parent, "Testing...", true);
        progress.setWindowModality(Qt::WindowModal);
        progress.show();
        QVERIFY(progress.windowHandle());
        QCOMPARE(progress.windowHandle()->transientParent(), parent->windowHandle());
    }
}

//Escape should never hide a progress dialog while the work is still going, as
//that would unlock the window behind it.
void BandageTests::progressDialogEscape()
{
    for (bool canCancel : {true, false})
    {
        MyProgressDialog progress(0, "Testing...", canCancel);
        QSignalSpy halt(&progress, SIGNAL(halt()));
        progress.show();

        //Pressing Escape again should not cancel twice.
        for (int i = 0; i < 2; ++i)
        {
            QTest::keyClick(&progress, Qt::Key_Escape);
            QVERIFY(progress.isVisible());
            QCOMPARE(progress.wasCancelled(), canCancel);
            QCOMPARE(halt.count(), canCancel ? 1 : 0);
        }
    }
}

//Run the event loop and quit, as happens with Command-Q on a Mac. This returns
//false if something stopped Bandage from quitting.
static bool quitFromEventLoop(int delayMs)
{
    QObject context;
    QTimer::singleShot(delayMs, &context, []() {QCoreApplication::quit();});
    QTimer::singleShot(delayMs + 10000, &context, []() {QCoreApplication::exit(1);});
    return QApplication::exec() == 0;
}

//Closing a progress dialog (e.g. Alt+F4) should act like Escape, but it must not
//stop Bandage from quitting.
void BandageTests::progressDialogClose()
{
    for (bool canCancel : {true, false})
    {
        MyProgressDialog progress(0, "Testing...", canCancel);
        QSignalSpy halt(&progress, SIGNAL(halt()));
        progress.show();

        for (int i = 0; i < 2; ++i)
        {
            QVERIFY(!progress.close());
            QVERIFY(progress.isVisible());
            QCOMPARE(progress.wasCancelled(), canCancel);
            QCOMPARE(halt.count(), canCancel ? 1 : 0);
        }

        QVERIFY(quitFromEventLoop(0));
        QVERIFY(!progress.isVisible());
        QCOMPARE(halt.count(), canCancel ? 1 : 0);
    }

    //Quitting should also cancel the work.
    MyProgressDialog progress(0, "Testing...", true);
    progress.show();
    QVERIFY(quitFromEventLoop(0));
    QVERIFY(progress.wasCancelled());
}

void BandageTests::simpleComponentLayout_data()
{
    QTest::addColumn<bool>("doubleMode");
    QTest::addColumn<bool>("linear");
    QTest::newRow("single") << false << false;
    QTest::newRow("double") << true << false;
    QTest::newRow("linear") << false << true;
    QTest::newRow("double-linear") << true << true;
}

void BandageTests::simpleComponentLayout()
{
    QFETCH(bool, doubleMode);
    QFETCH(bool, linear);
    createGlobals();
    QTemporaryFile graph(QDir::tempPath() + "/XXXXXX.gfa");
    QVERIFY(graph.open());
    graph.write("S\t1\t*\tLN:i:45\nS\t2\t*\tLN:i:20\nL\t1\t+\t2\t-\t0M\n"
                "S\t3\t*\tLN:i:30\nL\t3\t+\t3\t+\t0M\n"
                "S\t4\t*\tLN:i:40\nS\t5\t*\tLN:i:15\nL\t4\t+\t5\t-\t0M\nL\t5\t-\t4\t+\t0M\n"
                "L\t5\t+\t5\t+\t0M\n"
                "S\t6\t*\tLN:i:12\nL\t6\t+\t6\t+\t0M\n"
                "S\t7\t*\tLN:i:2000\n"
                "S\t8\t*\tLN:i:10\nS\t9\t*\tLN:i:60\nS\t10\t*\tLN:i:15\n"
                "L\t8\t+\t8\t+\t0M\nL\t8\t+\t9\t+\t0M\nL\t10\t+\t8\t+\t0M\n");
    graph.close();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(graph.fileName()));
    g_settings->nodeLengthMode = MANUAL_NODE_LENGTH;
    g_settings->manualNodeLengthPerMegabase = 1000000;
    g_settings->nodeSegmentLength = 20;
    g_settings->edgeLength = 8;
    g_settings->doubleMode = doubleMode;
    g_settings->linearLayout = linear;
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges({}, 0);
    g_assemblyGraph->layoutGraph();

    // Read layout points before the display offset for double mode.
    auto points = [](QString name) {
        auto *node = g_assemblyGraph->m_deBruijnGraphNodes.value(name);
        auto *path = node->getOgdfNode();
        if (!path)
            path = node->getReverseComplement()->getOgdfNode();
        auto *attributes = g_assemblyGraph->m_graphAttributes;
        QList<QPointF> result;
        for (auto v : path->m_ogdfNodes)
            result.append(QPointF(attributes->x(v), attributes->y(v)));
        if (!node->inOgdf())
            std::reverse(result.begin(), result.end());
        return result;
    };

    // A chain with a reversed second node and a long isolated node.
    auto chain = points("1+") + points("2-");
    QCOMPARE(chain.size(), 6);
    const QList<double> offsets = {0, 15, 30, 45, 53, 73};
    for (int i = 0; i < chain.size(); ++i)
        QCOMPARE(chain[i] - chain.first(), QPointF(offsets[i], 0));
    // In double linear mode either strand can sort first for the same name.
    auto positiveFirst = [](QString name) {
        return g_assemblyGraph->m_deBruijnGraphNodes.value(name + "+")->inOgdf();
    };
    auto line = points(positiveFirst("7") ? "7+" : "7-");
    QCOMPARE(line.size(), 101);
    for (int i = 0; i < line.size(); ++i)
        QCOMPARE(line[i] - line.first(), QPointF(20 * i, 0));

    // A one-segment loop is still a straight node with a curved return edge.
    auto shortLoop = points(positiveFirst("6") ? "6+" : "6-");
    QCOMPARE(shortLoop.size(), 2);
    QCOMPARE(shortLoop.last() - shortLoop.first(), QPointF(12, 0));
    QVERIFY(qAbs(shortLoop.first().y() - line.first().y()) >= g_settings->componentSeparation.val);

    // A one-segment node with a return edge in the middle of a chain.
    auto throughLoop = points("10+") + points("8+") + points("9+");
    const QList<double> loopOffsets = {0, 15, 23, 33, 41, 61, 81, 101};
    QCOMPARE(throughLoop.size(), loopOffsets.size());
    const int direction = throughLoop.first().x() < throughLoop.last().x() ? 1 : -1;
    for (int i = 0; i < throughLoop.size(); ++i)
        QCOMPARE(throughLoop[i] - throughLoop.first(), QPointF(direction * loopOffsets[i], 0));

    // Verify the order and arc lengths around a triangle and an unequal ring.
    auto checkRing = [](const QList<QPointF> &ring, const QList<double> &arcs) {
        QCOMPARE(ring.size(), arcs.size());
        double circumference = 0;
        for (double arc : arcs)
            circumference += arc;
        const double radius = circumference / (2 * std::acos(-1.0));
        double distance = arcs.last() / 2;
        QPointF centre;
        for (int i = 0; i < ring.size(); ++i) {
            double angle = distance / radius;
            QPointF c = ring[i] - QPointF(radius * sin(angle), -radius * cos(angle));
            if (i == 0)
                centre = c;
            QVERIFY(QLineF(centre, c).length() < 1e-8);
            distance += arcs[i];
        }
    };
    // A short closing edge opens to a 45-degree bend.
    checkRing(points(positiveFirst("3") ? "3+" : "3-"), {15, 15, 10});
    // The extra return edge on node 5 should leave the ring unchanged.
    auto ring = positiveFirst("4") ? points("4+") + points("5-") : points("4-") + points("5+");
    checkRing(ring, {20, 20, 8, 15, 8});

    // A bend between 45 and 60 degrees keeps its requested closing length.
    g_assemblyGraph->clearOgdfGraphAndResetNodes();
    g_settings->edgeLength = 12;
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges({}, 0);
    g_assemblyGraph->layoutGraph();
    checkRing(points(positiveFirst("3") ? "3+" : "3-"), {15, 15, 12});
}

void BandageTests::layoutStiffness()
{
    createGlobals();
    // A symmetric fork, with one branch on the reverse strand.
    QTemporaryFile graph(QDir::tempPath() + "/XXXXXX.gfa");
    QVERIFY(graph.open());
    graph.write("S\t1\t*\tLN:i:10\nS\t2\t*\tLN:i:10\nS\t3\t*\tLN:i:10\n"
                "L\t1\t+\t2\t+\t0M\nL\t1\t+\t3\t-\t0M\n");
    graph.close();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(graph.fileName()));
    g_settings->nodeLengthMode = MANUAL_NODE_LENGTH;
    g_settings->manualNodeLengthPerMegabase = 1000000;
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges({}, 0);

    auto *positions = g_assemblyGraph->m_graphAttributes;
    auto point = [&](ogdf::node v) { return QPointF(positions->x(v), positions->y(v)); };
    auto path = [](QString name) { return g_assemblyGraph->m_deBruijnGraphNodes.value(name)->getOgdfNode(); };
    auto *stem = path("1+");
    auto left = path("2+")->getFirst();
    auto right = path("3+")->getLast();
    auto turn = [&](ogdf::node end) {
        QLineF incoming(point(stem->getFirst()), point(stem->getLast()));
        QLineF outgoing(point(stem->getLast()), point(end));
        double angle = incoming.angleTo(outgoing);
        return qMin(angle, 360.0 - angle);
    };

    g_assemblyGraph->layoutGraph();
    for (auto end : {left, right})
        QVERIFY(turn(end) > 20 && turn(end) < 50);
    // Sibling arms can form an acute angle without collapsing together.
    QVERIFY(QLineF(point(left), point(right)).length() > 5);
}

void BandageTests::stiffLayoutFreeTipAndShortSegment()
{
    createGlobals();
    // Both ends of the short second node connect to the same end of
    // the first. This puts competing angular forces on the short segment.
    QTemporaryFile graph(QDir::tempPath() + "/XXXXXX.gfa");
    QVERIFY(graph.open());
    graph.write("S\t1\t*\tLN:i:21\nS\t2\t*\tLN:i:5\nS\t3\t*\tLN:i:5\nS\t4\t*\tLN:i:5\n"
                "L\t1\t+\t2\t+\t0M\nL\t1\t+\t2\t-\t0M\n"
                "L\t2\t+\t3\t+\t0M\nL\t3\t+\t4\t+\t0M\n");
    graph.close();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(graph.fileName()));
    g_settings->nodeLengthMode = MANUAL_NODE_LENGTH;
    g_settings->manualNodeLengthPerMegabase = 1000000;
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges({}, 0);
    g_assemblyGraph->layoutGraph();

    auto *positions = g_assemblyGraph->m_graphAttributes;
    auto point = [&](ogdf::node v) { return QPointF(positions->x(v), positions->y(v)); };
    auto *tip = g_assemblyGraph->m_deBruijnGraphNodes.value("1+")->getOgdfNode();
    auto *shortNode = g_assemblyGraph->m_deBruijnGraphNodes.value("2+")->getOgdfNode();
    QCOMPARE(tip->m_ogdfNodes.size(), size_t(3));
    QLineF first(point(tip->getFirst()), point(tip->getSecond()));
    QLineF second(point(tip->getSecond()), point(tip->getLast()));
    const double turn = first.angleTo(second);
    QVERIFY(qMin(turn, 360.0 - turn) < 5);
    QVERIFY(QLineF(point(shortNode->getFirst()), point(shortNode->getLast())).length() > 3);
}

void BandageTests::treeLayout()
{
    // Two forks joined by a long chain, above the multilevel cutoff.
    ogdf::Graph graph;
    auto left = graph.newNode();
    auto a = graph.newNode();
    auto b = graph.newNode();
    graph.newEdge(a, left);
    graph.newEdge(left, b);
    auto right = left;
    for (int i = 0; i < 60; ++i) {
        auto next = graph.newNode();
        graph.newEdge(next, right);
        right = next;
    }
    auto c = graph.newNode();
    auto d = graph.newNode();
    graph.newEdge(right, c);
    auto last = graph.newEdge(d, right);
    ogdf::GraphAttributes positions(graph, ogdf::GraphAttributes::nodeGraphics |
                                          ogdf::GraphAttributes::edgeGraphics);
    ogdf::EdgeArray<double> lengths(graph, 10);
    lengths[last] = 20;
    ogdf::FMMMLayout layout;
    layout.unitEdgeLength(1);
    layout.allowedPositions(ogdf::FMMMLayout::apAll);
    // Check the equal-angle geometry before coarsening or force refinement.
    const int cutoff = layout.minGraphSize();
    layout.minGraphSize(graph.numberOfNodes());
    layout.forceScalingFactor(1e-20);
    auto point = [&](ogdf::node v) { return QPointF(positions.x(v), positions.y(v)); };
    for (int seed : {1, 2, 3}) {
        layout.randSeed(seed);
        layout.call(positions, lengths);
        // Four leaves give each pair of siblings a 90-degree angle.
        QCOMPARE(QLineF(point(left), point(right)).length(), 600.0);
        QCOMPARE(QLineF(point(a), point(b)).length(), std::sqrt(200.0));
        QCOMPARE(QLineF(point(c), point(d)).length(), std::sqrt(500.0));
        ogdf::edge e;
        forall_edges(e, graph)
            QCOMPARE(QLineF(point(e->source()), point(e->target())).length(), lengths[e]);
    }

    // Normal multilevel optimisation adjusts segments but preserves the total length.
    layout.minGraphSize(cutoff);
    layout.forceScalingFactor(0.05);
    layout.call(positions, lengths);
    double total = 0;
    ogdf::edge e;
    forall_edges(e, graph)
        total += QLineF(point(e->source()), point(e->target())).length();
    QCOMPARE(total, 650.0);
    QVERIFY(qAbs(QLineF(point(d), point(right)).length() - lengths[last]) > 1e-6);
}

void BandageTests::treeLayoutExceptions()
{
    ogdf::Graph graph;
    auto centre = graph.newNode();
    auto tip = graph.newNode();
    graph.newEdge(centre, tip);
    graph.newEdge(centre, graph.newNode());
    graph.newEdge(centre, graph.newNode());
    ogdf::GraphAttributes positions(graph, ogdf::GraphAttributes::nodeGraphics |
                                          ogdf::GraphAttributes::edgeGraphics);
    ogdf::FMMMLayout layout;
    layout.stepsForRotatingComponents(0);
    layout.forceScalingFactor(1e-20);
    layout.resizeDrawing(false);
    layout.allowedPositions(ogdf::FMMMLayout::apAll);
    layout.initialPlacementForces(ogdf::FMMMLayout::ipfKeepPositions);
    ogdf::node v;
    forall_nodes(v, graph)
        positions.x(v) = 10 * v->index();
    layout.call(positions);
    QCOMPARE(positions.x(tip) - positions.x(centre), 10.0);

    // A hidden cycle should still get the requested grid placement.
    graph.newEdge(tip, centre);
    layout.initialPlacementForces(ogdf::FMMMLayout::ipfUniformGrid);
    layout.call(positions);
    QCOMPARE(positions.x(tip), positions.x(centre));
}

void BandageTests::branchedCycleLayout()
{
    // Unequal arcs of 60, 60, 120 and 120 degrees. The two attachments
    // are 60 degrees apart, so each gets 30 degrees on the near side and 90 on the far side.
    ogdf::Graph graph;
    auto a = graph.newNode();
    auto b = graph.newNode();
    auto c = graph.newNode();
    auto d = graph.newNode();
    graph.newEdge(b, a);
    graph.newEdge(b, c);
    auto cd = graph.newEdge(d, c);
    auto da = graph.newEdge(d, a);
    auto tip = graph.newNode();
    graph.newEdge(tip, a);
    auto fork = graph.newNode();
    graph.newEdge(b, fork);
    auto x = graph.newNode();
    auto y = graph.newNode();
    graph.newEdge(x, fork);
    graph.newEdge(fork, y);

    ogdf::GraphAttributes positions(graph, ogdf::GraphAttributes::nodeGraphics |
                                          ogdf::GraphAttributes::edgeGraphics);
    ogdf::EdgeArray<double> lengths(graph, 10);
    lengths[cd] = lengths[da] = 20;
    ogdf::FMMMLayout layout;
    layout.unitEdgeLength(1);
    layout.allowedPositions(ogdf::FMMMLayout::apAll);
    layout.forceScalingFactor(1e-20);
    layout.resizeDrawing(false);
    layout.call(positions, lengths);
    auto point = [&](ogdf::node v) { return QPointF(positions.x(v), positions.y(v)); };
    const double radius = 60 / (2 * std::acos(-1.0));
    QPointF centre = (point(b) + point(d)) / 2;
    for (auto v : {a, b, c, d})
        QCOMPARE(QLineF(centre, point(v)).length(), radius);
    QCOMPARE(QLineF(point(a), point(b)).length(), radius);
    // Both arms follow their sector midpoints, 30 degrees off radial.
    QCOMPARE(QLineF(point(tip), point(fork)).length(), radius + std::sqrt(300.0));
    // The two leaves share the fork's 120-degree sector equally.
    QCOMPARE(QLineF(point(x), point(y)).length(), 10.0);
}

void BandageTests::shortBranchedCycle()
{
    // Simplification merges the two edges of a one-segment loop. Its
    // two attached branches should share an outward semicircle.
    ogdf::Graph graph;
    auto a = graph.newNode();
    auto b = graph.newNode();
    graph.newEdge(a, b);
    graph.newEdge(b, a);
    auto x = graph.newNode();
    auto y = graph.newNode();
    graph.newEdge(x, a);
    graph.newEdge(a, y);
    ogdf::GraphAttributes positions(graph, ogdf::GraphAttributes::nodeGraphics |
                                          ogdf::GraphAttributes::edgeGraphics);
    ogdf::FMMMLayout layout;
    layout.unitEdgeLength(10);
    layout.allowedPositions(ogdf::FMMMLayout::apAll);
    layout.forceScalingFactor(1e-20);
    layout.resizeDrawing(false);
    layout.call(positions);
    auto point = [&](ogdf::node v) { return QPointF(positions.x(v), positions.y(v)); };
    QCOMPARE(QLineF(point(a), point(b)).length(), 10.0);
    QCOMPARE(QLineF(point(x), point(y)).length(), std::sqrt(200.0));
    QVERIFY(QLineF(point(b), point(x)).length() > 15.0);
}

void BandageTests::bubbleTreeLayout_data()
{
    QTest::addColumn<bool>("branched");
    QTest::newRow("chain") << false;
    QTest::newRow("branched") << true;
}

void BandageTests::bubbleTreeLayout()
{
    QFETCH(bool, branched);
    ogdf::Graph graph;
    auto a = graph.newNode();
    auto b = graph.newNode();
    auto c = graph.newNode();
    auto d = graph.newNode();
    auto x = graph.newNode();
    auto y = graph.newNode();
    auto z = graph.newNode();
    auto middle = graph.newNode();
    graph.newEdge(graph.newNode(), a);
    // Two arms with different lengths, one traversed in reverse.
    graph.newEdge(a, x);
    graph.newEdge(x, b);
    auto long1 = graph.newEdge(b, y);
    auto long2 = graph.newEdge(y, a);
    graph.newEdge(b, middle);
    graph.newEdge(middle, c);
    if (branched)
        graph.newEdge(middle, graph.newNode());
    // One arm of the second bubble is a direct edge.
    graph.newEdge(c, d);
    graph.newEdge(c, z);
    graph.newEdge(z, d);
    graph.newEdge(d, graph.newNode());

    ogdf::GraphAttributes positions(graph, ogdf::GraphAttributes::nodeGraphics |
                                          ogdf::GraphAttributes::edgeGraphics);
    ogdf::EdgeArray<double> lengths(graph, 10);
    lengths[long1] = lengths[long2] = 20;
    ogdf::FMMMLayout layout;
    layout.unitEdgeLength(1);
    layout.allowedPositions(ogdf::FMMMLayout::apAll);
    layout.forceScalingFactor(1e-20);
    layout.resizeDrawing(false);
    auto point = [&](ogdf::node v) { return QPointF(positions.x(v), positions.y(v)); };
    for (int seed : {1, 2, 3}) {
        layout.randSeed(seed);
        layout.call(positions, lengths);
        QCOMPARE(QLineF(point(a), point(b)).length(), 30.0);
        QCOMPARE(QLineF(point(c), point(d)).length(), 15.0);
        // The longer arm bows twice as far on the opposite side.
        QPointF mid = (point(a) + point(b)) / 2;
        QVERIFY(QLineF(mid, point(x)).length() > 1);
        QVERIFY(QLineF(mid - 2 * (point(x) - mid), point(y)).length() < 1e-8);
        QVERIFY(QLineF((point(c) + point(d)) / 2, point(z)).length() > 1);
        double span = QLineF(point(b), point(c)).length();
        QCOMPARE(span, branched ? std::sqrt(300.0) : 20.0);
    }
}

void BandageTests::untwistSplit_data()
{
    QTest::addColumn<int>("tailIndex");
    QTest::addColumn<bool>("reverseArm");
    QTest::addColumn<bool>("crossed");
    QTest::newRow("paths 1 and 2") << 2 << false << true;
    QTest::newRow("paths 1 and 3") << 1 << false << true;
    QTest::newRow("paths 2 and 3") << 0 << false << true;
    QTest::newRow("reversed arm") << 0 << true << true;
    QTest::newRow("already clear") << 0 << true << false;
}

void BandageTests::untwistSplit()
{
    QFETCH(int, tailIndex);
    QFETCH(bool, reverseArm);
    QFETCH(bool, crossed);
    ogdf::Graph graph;
    ogdf::GraphAttributes positions(graph, ogdf::GraphAttributes::nodeGraphics |
                                          ogdf::GraphAttributes::edgeGraphics);
    auto vertex = [&](double x, double y) {
        auto v = graph.newNode();
        positions.x(v) = x;
        positions.y(v) = y;
        return v;
    };
    auto split = vertex(20, 20);
    auto tail = vertex(10, 20);
    auto a = vertex(30, 10);
    auto b = vertex(30, 30);
    auto c = vertex(40, crossed ? 30 : 10);
    auto d = vertex(40, crossed ? 10 : 30);
    auto join = vertex(50, 20);

    // Insert the tail in each possible slot in the split's adjacency list.
    if (tailIndex == 0) graph.newEdge(tail, split);
    if (reverseArm) graph.newEdge(a, split);
    else graph.newEdge(split, a);
    if (tailIndex == 1) graph.newEdge(tail, split);
    graph.newEdge(split, b);
    if (tailIndex == 2) graph.newEdge(tail, split);
    graph.newEdge(a, c);
    graph.newEdge(c, join);
    graph.newEdge(b, d);
    graph.newEdge(d, join);
    // A four-way join prevents a second attempt from the opposite end.
    graph.newEdge(join, vertex(60, 10));
    graph.newEdge(join, vertex(60, 30));

    // Following either direction around a loop must stop back at its junction.
    auto top = vertex(0, 10);
    auto bottom = vertex(0, 30);
    graph.newEdge(tail, top);
    graph.newEdge(top, bottom);
    graph.newEdge(bottom, tail);

    // Keep the supplied geometry effectively fixed apart from untwisting
    // and the translation applied by component packing.
    ogdf::FMMMLayout layout;
    layout.initialPlacementForces(ogdf::FMMMLayout::ipfKeepPositions);
    layout.forceScalingFactor(1e-20);
    layout.resizeDrawing(false);
    layout.stepsForRotatingComponents(0);
    layout.call(positions);
    QVERIFY(positions.y(a) < positions.y(b));
    QCOMPARE(positions.y(c), positions.y(a));
    QCOMPARE(positions.y(d), positions.y(b));
    QCOMPARE(positions.y(top), positions.y(a));
    QCOMPARE(positions.y(bottom), positions.y(b));
}

void BandageTests::nodeShapeAfterEdits_data()
{
    QTest::addColumn<bool>("doubleMode");
    QTest::newRow("plain") << false;
    QTest::newRow("arrow") << true;
}

void BandageTests::nodeShapeAfterEdits()
{
    QFETCH(bool, doubleMode);
    createGlobals();
    g_settings->doubleMode = doubleMode;
    g_settings->averageNodeWidth = 4.0;
    DeBruijnNode node("1+", 1.0, "ACGT");
    MyGraphicsScene scene;
    auto * item = new GraphicsItemNode(&node, std::vector<QPointF>{{0, 0}, {20, 0}});
    item->setFlag(QGraphicsItem::ItemIsSelectable);
    scene.addItem(item);

    //Check both the outline and the scene's hit testing after a width change.
    QVERIFY(!scene.items(QPointF(4, 5)).contains(item));
    QCOMPARE(item->shape().boundingRect().height(), 4.0);
    g_settings->averageNodeWidth = 12.0;
    item->setWidth();
    QCOMPARE(item->shape().boundingRect().height(), 12.0);
    QVERIFY(scene.items(QPointF(4, 5)).contains(item));

    //Drag the entire node, then just its tip. The short arrow becomes a triangle.
    item->setSelected(true);
    QGraphicsSceneMouseEvent move(QEvent::GraphicsSceneMouseMove);
    move.setLastPos(QPointF(0, 0));
    move.setPos(QPointF(0, 30));
    item->mouseMoveEvent(&move);
    QVERIFY(!scene.items(QPointF(4, 5)).contains(item));
    QVERIFY(scene.items(QPointF(4, 35)).contains(item));

    item->setSelected(false);
    g_settings->nodeDragging = ONE_PIECE;
    QGraphicsSceneMouseEvent press(QEvent::GraphicsSceneMousePress);
    press.setPos(QPointF(20, 30));
    item->mousePressEvent(&press);
    move.setLastPos(press.pos());
    move.setPos(QPointF(4, 30));
    item->mouseMoveEvent(&move);
    GraphicsItemNode expected(&node, std::vector<QPointF>{{0, 30}, {4, 30}});
    QCOMPARE(item->shape(), expected.shape());
    QCOMPARE(item->boundingRect(), expected.boundingRect());
    QCOMPARE(scene.items(QPointF(3, 34)).contains(item), !doubleMode);
    QVERIFY(!scene.items(QPointF(10, 30)).contains(item));
}

void BandageTests::nearlyStraightNodeShape()
{
    createGlobals();
    g_settings->averageNodeWidth = 5.0;
    DeBruijnNode node("1+", 1.0, "ACGT");
    const std::vector<QPointF> points{{10, 25}, {30, 25 + 1e-8}, {50, 25}};
    for (bool arrow : {true, false})
    {
        g_settings->doubleMode = arrow;
        GraphicsItemNode item(&node, points);
        const auto shape = item.shape();
        QVERIFY(shape.contains(QPointF(30, 25)));
        QVERIFY(shape.simplified().contains(QPointF(30, 25))); // Selection outline
        QVERIFY(shape.contains(QPointF(49, 25)));
        QCOMPARE(shape.contains(QPointF(49, 27)), !arrow);
    }
}

void BandageTests::duplicateNodePicking()
{
    createGlobals();
    QTemporaryFile graph(QDir::tempPath() + "/XXXXXX.gfa");
    QVERIFY(graph.open());
    graph.write("S\t1\tACGT\nS\t2\tTGCA\nS\t3\tGAAC\nS\t4\tGCGC\n"
                "L\t1\t+\t2\t+\t0M\nL\t2\t+\t3\t+\t0M\nL\t3\t+\t4\t+\t0M\n");
    graph.close();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(graph.fileName()));
    g_settings->doubleMode = true;
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges({}, 0);
    g_assemblyGraph->layoutGraph();
    MyGraphicsScene scene;
    g_assemblyGraph->addGraphicsItemsToScene(&scene);
    const auto & nodes = g_assemblyGraph->m_deBruijnGraphNodes;
    QVERIFY(g_assemblyGraph->mergeNodes({nodes.value("1+"), nodes.value("2+")}, &scene, true));
    g_assemblyGraph->duplicateNodePair(nodes.value("3+"), &scene);

    // All four strands share the split depth. The copies overlap, but
    // each must be pickable along its own shaft.
    const double relativeDepth = nodes.value("3+")->getDepthRelativeToMeanDrawnDepth();
    QVERIFY(relativeDepth < 1.0);
    for (auto name : {"3+", "3-", "3_copy+", "3_copy-"})
    {
        auto * node = nodes.value(name);
        QVERIFY(node);
        QCOMPARE(node->getDepthRelativeToMeanDrawnDepth(), relativeDepth);
        auto * item = node->getGraphicsItemNode();
        QVERIFY(item);
        for (double fraction : {0.1, 0.5, 0.9})
            QVERIFY2(scene.items(item->findLocationOnPath(fraction)).contains(item), name);
    }
    // The two copies are horizontal mirror images, including their widths.
    QCOMPARE(nodes.value("3_copy-")->getGraphicsItemNode()->shape().boundingRect().height(),
             nodes.value("3_copy+")->getGraphicsItemNode()->shape().boundingRect().height());
}

void BandageTests::nodeNameLabels_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("displayed");
    const QString prefix(100, 'a');
    QTest::newRow("short") << QString("node") << QString("node");
    QTest::newRow("100") << prefix << prefix;
    QTest::newRow("101") << prefix + "b" << prefix + "...";
    QTest::newRow("very long") << prefix + QString(6927, 'b') << prefix + "...";

    // The 100th character occupies two UTF-16 code units.
    const QString unicode = QString(99, 'a') + QStringLiteral("\U0001D465");
    QTest::newRow("unicode 100") << unicode << unicode;
    QTest::newRow("unicode 101") << unicode + "b" << unicode + "...";
}

void BandageTests::nodeNameLabels()
{
    QFETCH(QString, name);
    QFETCH(QString, displayed);
    createGlobals();
    g_settings->displayNodeNames = true;
    g_settings->displayNodeCustomLabels = true;
    g_settings->displayNodeCsvData = true;
    const QString custom(120, 'c'), csv(120, 'd');
    DeBruijnNode node(name + "+", 1.0, "ACGT");
    DeBruijnNode reverse(name + "-", 1.0, "ACGT");
    node.setReverseComplement(&reverse);
    node.setCustomLabel(custom);
    node.setCsvData({csv});
    GraphicsItemNode item(&node, std::vector<QPointF>{{0, 0}, {20, 0}});
    QCOMPARE(item.getNodeText(true), QStringList({custom, displayed, csv}));
    QCOMPARE(item.getNodeText(false), QStringList({custom, name, csv}));
    QCOMPARE(node.getName(), name + "+");

    g_settings->doubleMode = true;
    QCOMPARE(item.getNodeText(true), QStringList({custom, displayed + "+", csv}));
    GraphicsItemNode reverseItem(&reverse, std::vector<QPointF>{{20, 0}, {0, 0}});
    QCOMPARE(reverseItem.getNodeText(true), QStringList{displayed + "-"});
    QCOMPARE(reverseItem.getNodeText(false), QStringList{name + "-"});
}

// Keep the exact frames that failed the comparison. Grabbing again could
// lose a transient difference, and a one-level colour change is hard to see.
static void saveNodeNameMismatch(const QImage &before, const QImage &after)
{
    qInfo() << "Before rename" << before << before.colorSpace();
    qInfo() << "After rename" << after << after.colorSpace();
    const QString path = qEnvironmentVariable("BANDAGE_TEST_ARTIFACTS");
    if (path.isEmpty())
        return;
    QDir dir(path);
    if (!dir.mkpath("."))
    {
        qWarning() << "Cannot create" << dir.absolutePath();
        return;
    }
    auto save = [&](const QImage &image, const QString &name) {
        if (!image.save(dir.filePath(name)))
            qWarning() << "Cannot save" << dir.filePath(name);
    };
    save(before, "before.png");
    save(after, "after.png");
    if (before.size() != after.size())
        return;

    QImage diff = before.convertToFormat(QImage::Format_RGB32);
    QByteArray pixels("x\ty\tbefore_argb\tafter_argb\n");
    int changed = 0;
    for (int y = 0; y < before.height(); ++y)
        for (int x = 0; x < before.width(); ++x)
        {
            const QColor a = before.pixelColor(x, y);
            const QColor b = after.pixelColor(x, y);
            if (a == b)
                continue;
            ++changed;
            diff.setPixelColor(x, y, Qt::magenta);
            pixels += QByteArray::number(x) + '\t' + QByteArray::number(y) + '\t'
                    + a.name(QColor::HexArgb).toLatin1() + '\t' + b.name(QColor::HexArgb).toLatin1() + '\n';
        }
    qInfo() << changed << "changed pixels marked in magenta in" << dir.absolutePath();
    save(diff, "diff.png");
    QFile file(dir.filePath("pixels.tsv"));
    if (!file.open(QIODevice::WriteOnly) || file.write(pixels) != pixels.size() || !file.flush())
        qWarning() << "Cannot save" << file.fileName() << file.errorString();
}

void BandageTests::nodeNameRendering()
{
    createGlobals();
    QScopedValueRollback<double> zoom(g_absoluteZoom, 1.0);
    g_settings->displayNodeNames = true;
    g_settings->positionTextNodeCentre = true;
    const QString prefix(100, 'i');
    DeBruijnNode node(prefix + QString(100, 'W') + "+", 1.0, "ACGT");
    DeBruijnNode reverse("reverse-", 1.0, "ACGT");
    node.setReverseComplement(&reverse);
    MyGraphicsScene scene;
    scene.setSceneRect(0, 0, 600, 100);
    scene.addItem(new GraphicsItemNode(&node, std::vector<QPointF>{{100, 50}, {500, 50}}));
    g_graphicsView->setScene(&scene);
    g_graphicsView->resize(640, 140);
    g_graphicsView->setAttribute(Qt::WA_DontShowOnScreen);
    g_graphicsView->show();
    auto render = [&](bool wholeScene) {
        QImage image(g_graphicsView->viewport()->size(), QImage::Format_RGB32);
        image.fill(Qt::white);
        QPainter painter(&image);
        if (wholeScene)
            scene.render(&painter);
        else
            g_graphicsView->render(&painter);
        painter.end();
        return image;
    };

    // Only the exported images should distinguish names with the same prefix.
    auto * viewport = g_graphicsView->viewport();
    const QImage screen = viewport->grab().toImage();
    const QImage viewExport = render(false);
    const QImage sceneExport = render(true);
    node.setName(prefix + QString(100, 'i') + "+");
    const QImage renamed = viewport->grab().toImage();
    if (renamed != screen || !qFuzzyCompare(renamed.devicePixelRatio(), screen.devicePixelRatio()))
        saveNodeNameMismatch(screen, renamed);
    QCOMPARE(renamed, screen);
    QVERIFY(render(false) != viewExport);
    QVERIFY(render(true) != sceneExport);
    g_settings->displayNodeNames = false;
    QVERIFY(viewport->grab().toImage() != screen);
    g_graphicsView->hide();
}

//A cancelled layout should still give a usable drawing, and the graph can then
//be drawn again as normal.
void BandageTests::layoutCancelled()
{
    createGlobals();
    MainWindow window;
    //The window takes ownership of the graphics view, but createGlobals deletes it.
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    QVERIFY(QMetaObject::invokeMethod(&window, "loadGraph", Q_ARG(QString, testDirectory + "big_test.LastGraph")));

    for (bool cancel : {true, false})
    {
        QVERIFY(QMetaObject::invokeMethod(&window, "drawGraph"));
        auto * progress = window.findChild<MyProgressDialog *>();
        QVERIFY(progress);
        if (cancel)
            progress->close();
        QCOMPARE(progress->wasCancelled(), cancel);
        QTRY_VERIFY_WITH_TIMEOUT(window.findChild<MyProgressDialog *>() == 0, 60000);

        QVERIFY(!g_graphicsView->scene()->items().isEmpty());
        const QRectF rect = g_graphicsView->scene()->sceneRect();
        QVERIFY(qIsFinite(rect.width()) && rect.width() > 0.0);
        QVERIFY(qIsFinite(rect.height()) && rect.height() > 0.0);
    }
}

//Quitting should stop a running layout before the graph is deleted.
void BandageTests::quitDuringLayout()
{
    for (int delayMs : {0, 5, 50})
    {
        createGlobals();
        MainWindow window;
        auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
        window.show();
        QVERIFY(QMetaObject::invokeMethod(&window, "loadGraph", Q_ARG(QString, testDirectory + "big_test.LastGraph")));
        QVERIFY(QMetaObject::invokeMethod(&window, "drawGraph"));
        QVERIFY(quitFromEventLoop(delayMs));
        QVERIFY(!window.isVisible());
    }
}

#ifdef Q_OS_MACOS
void BandageTests::finderOpen()
{
    createGlobals();
    MainWindow window;
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    QTemporaryDir dir;
    const QString first = dir.filePath(QString::fromUtf8("Graph café 日本語.gfa"));
    const QString second = testDirectory + "test_query_paths.gfa";
    QVERIFY(QFile::copy(testDirectory + "test_plasmids.gfa", first));
    auto openFile = [](const QString & path) {
        QFileOpenEvent event(QUrl::fromLocalFile(path));
        QApplication::sendEvent(qApp, &event);
    };

    // On launch, Qt can deliver a whole selection before the window is ready.
    openFile(first);
    openFile(second);
    window.show();
    QTRY_COMPARE(window.windowTitle(), "Bandage - " + first);
    QVERIFY(g_assemblyGraph->m_deBruijnGraphNodes.contains("232+"));
    QVERIFY(g_graphicsView->scene()->items().isEmpty());

    // Don't replace a graph while another operation is using it.
    MyProgressDialog progress(&window, "Busy", false);
    progress.setWindowModality(Qt::WindowModal);
    progress.show();
    openFile(second);
    QApplication::processEvents();
    QCOMPARE(window.windowTitle(), "Bandage - " + first);
    progress.hide();
    QTRY_COMPARE(window.windowTitle(), "Bandage - " + second);

    // A user can also explicitly open an unregistered format.
    openFile(testDirectory + "test.fastg");
    QTRY_COMPARE(g_assemblyGraph->m_deBruijnGraphNodes.size(), 88);
}

void BandageTests::finderOpenDuringLayout()
{
    createGlobals();
    const QString first = testDirectory + "big_test.LastGraph";
    const QString second = testDirectory + "test_plasmids.gfa";
    MainWindow window(first, true); // Bandage load <graph> --draw
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    window.show();
    QCoreApplication::sendPostedEvents(&window, QEvent::MetaCall);
    QCOMPARE(window.windowTitle(), "Bandage - " + first);
    QVERIFY(window.findChild<MyProgressDialog *>());

    QFileOpenEvent event(QUrl::fromLocalFile(second));
    QApplication::sendEvent(qApp, &event);
    QTRY_COMPARE_WITH_TIMEOUT(window.windowTitle(), "Bandage - " + second, 60000);
    QVERIFY(!window.findChild<MyProgressDialog *>());
    QVERIFY(g_graphicsView->scene()->items().isEmpty());
}
#endif

//The Tab key should move through these widgets in the order they appear.
void BandageTests::tabOrder()
{
    createGlobals();
    MainWindow window;
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    BlastHitFiltersDialog filters;

    const QList<QPair<QWidget *, QStringList> > orders = {
        {&window, {"blastHitsCheckBox", "csvCheckBox"}},
        {&window, {"selectNodesButton", "selectedNodesTextEdit", "setNodeCustomColourButton",
                   "setNodeCustomLabelButton", "selectedEdgesTextEdit"}},
        {&filters, {"bitScoreCheckBox", "bitScoreSpinBox"}}};
    for (const auto & order : orders)
    {
        QWidget * widget = order.first->findChild<QWidget *>(order.second.first());
        QVERIFY(widget);
        for (const QString & name : order.second.mid(1))
        {
            //Skip labels and the widgets inside spin boxes and text boxes.
            QWidget * expected = order.first->findChild<QWidget *>(name);
            QVERIFY(expected);
            QWidget * previous = widget;
            do
                widget = widget->nextInFocusChain();
            while (widget != expected && (!(widget->focusPolicy() & Qt::TabFocus) || previous->isAncestorOf(widget)));
            QCOMPARE(widget->objectName(), name);
        }
    }
}

//Graph edits clear all BLAST data. The main window's query box should then go
//back to a disabled "none", as it is before any search, and later searches
//should fill it again.
void BandageTests::blastQueryBoxAfterGraphEdit()
{
    createGlobals();
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";

    MainWindow window;
    //The window takes ownership of the graphics view, but createGlobals deletes it.
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    auto * queryBox = window.findChild<QComboBox *>("blastQueryComboBox");
    QVERIFY(queryBox);

    QVERIFY(QMetaObject::invokeMethod(&window, "loadGraph", Q_ARG(QString, testDirectory + "test_query_paths.gfa")));
    QVERIFY(!g_assemblyGraph->m_deBruijnGraphNodes.isEmpty());
    QCOMPARE(queryBox->currentText(), QString("none"));
    QVERIFY(!queryBox->isEnabled());
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));

    for (int i = 0; i < 2; ++i)
    {
        QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
        QVERIFY(QMetaObject::invokeMethod(&window, "blastChanged"));
        QCOMPARE(queryBox->currentText(), QString("all"));
        QCOMPARE(queryBox->count(), g_blastSearch->m_blastQueries.getQueryCount() + 1);
        QVERIFY(queryBox->isEnabled());

        //Each of the graph editing functions finishes by calling this.
        QVERIFY(QMetaObject::invokeMethod(&window, "cleanUpAllBlast"));
        QCOMPARE(queryBox->count(), 1);
        QCOMPARE(queryBox->currentText(), QString("none"));
        QVERIFY(!queryBox->isEnabled());
    }
}

//The query chosen in the main window's query box should stay chosen if it is
//renamed, including when an earlier query has no hits and so isn't in the box.
void BandageTests::blastQueryBoxAfterRename()
{
    createGlobals();

    QFile queryFile(testDirectory + "test_query_paths.fasta");
    QVERIFY(queryFile.open(QIODevice::ReadOnly));
    QTemporaryFile queriesWithMiss;
    QVERIFY(queriesWithMiss.open());
    queriesWithMiss.write(">no_hits\n" + QByteArray(100, 'A') + "\n" + queryFile.readAll());
    queriesWithMiss.close();
    g_settings->blastQueryFilename = queriesWithMiss.fileName();

    MainWindow window;
    //The window takes ownership of the graphics view, but createGlobals deletes it.
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    auto * queryBox = window.findChild<QComboBox *>("blastQueryComboBox");
    QVERIFY(queryBox);

    QVERIFY(QMetaObject::invokeMethod(&window, "loadGraph", Q_ARG(QString, testDirectory + "test_query_paths.gfa")));
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    QVERIFY(QMetaObject::invokeMethod(&window, "blastChanged"));

    BlastQueries & blastQueries = g_blastSearch->m_blastQueries;
    QVERIFY(!blastQueries.m_queries[0]->hasHits());
    QCOMPARE(queryBox->count(), blastQueries.getQueryCount()); //All but the first query, plus "all".

    BlastQuery * query = blastQueries.getQueryFromName("query2");
    QVERIFY(query);
    queryBox->setCurrentText("query2");
    blastQueries.renameQuery(query, "renamed");
    QVERIFY(QMetaObject::invokeMethod(&window, "blastChanged"));
    QCOMPARE(queryBox->currentText(), QString("renamed"));

    //Removing the chosen query should go back to showing all queries, not move
    //to a different one.
    g_blastSearch->clearSomeQueries({query});
    QVERIFY(QMetaObject::invokeMethod(&window, "blastChanged"));
    QCOMPARE(queryBox->currentText(), QString("all"));
}

//Renaming a query in the BLAST dialog should change that query, no matter how
//the table is sorted.
void BandageTests::blastRenameSortedQueries()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    BlastQueries & blastQueries = g_blastSearch->m_blastQueries;

    for (int column : {2, 4}) //Name and length
    {
        for (Qt::SortOrder order : {Qt::AscendingOrder, Qt::DescendingOrder})
        {
            QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
            BlastSearchDialog dialog;
            auto * queries = dialog.findChild<QTableWidget *>("blastQueriesTableWidget");
            auto * hits = dialog.findChild<QTableWidget *>("blastHitsTableWidget");
            QVERIFY(queries && hits);
            queries->sortByColumn(column, order);

            QMap<BlastQuery *, QString> expectedNames;
            for (BlastQuery * query : blastQueries.m_queries)
                expectedNames[query] = query->getName();

            //The second time, use a name which another query already has, so it
            //gets a suffix.  When sorted by name, renaming can move the row.
            for (bool nameTaken : {false, true})
            {
                const QString newName = nameTaken ? queries->item(0, 2)->text() : "a_new_name";
                auto * item = dynamic_cast<TableWidgetItemName *>(queries->item(queries->rowCount() - 1, 2));
                QVERIFY(item);
                BlastQuery * query = item->getQuery();
                item->setText(newName);
                expectedNames[query] = nameTaken ? newName + "_2" : newName;

                //The queries, both tables and the file given to BLAST should agree.
                QStringList headers;
                for (BlastQuery * q : blastQueries.m_queries)
                {
                    QCOMPARE(q->getName(), expectedNames[q]);
                    headers << ">" + q->getName();
                }
                for (int row = 0; row < queries->rowCount(); ++row)
                {
                    auto * nameItem = dynamic_cast<TableWidgetItemName *>(queries->item(row, 2));
                    QVERIFY(nameItem);
                    QCOMPARE(nameItem->text(), nameItem->getQuery()->getName());
                    auto * paths = qobject_cast<QPushButton *>(queries->cellWidget(row, 7));
                    QVERIFY(paths);
                    QCOMPARE(paths->text(), formatIntForDisplay(nameItem->getQuery()->getPathCount()));
                    if (column == 2 && row > 0)
                        QCOMPARE(queries->item(row - 1, 2)->text() < nameItem->text(), order == Qt::AscendingOrder);
                }
                QMap<QString, int> hitCounts;
                for (int row = 0; row < hits->rowCount(); ++row)
                    ++hitCounts[hits->item(row, 1)->text()];
                for (BlastQuery * q : blastQueries.m_queries)
                    QCOMPARE(hitCounts.value(q->getName()), q->hitCount());

                QFile file(g_blastSearch->tempFilePath("nucl_queries.fasta"));
                QCOMPARE(blastQueries.writeTempFile(file.fileName(), NUCLEOTIDE), QString());
                QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
                QStringList fileHeaders;
                for (QString line : QString(file.readAll()).split("\n"))
                    if (line.startsWith(">"))
                        fileHeaders << line;
                QCOMPARE(fileHeaders, headers);
            }
        }
    }
}

//BLAST only reports query names up to the first space, so a renamed query needs
//its name cleaned, as for loaded queries, or its hits will be lost.
void BandageTests::blastRenameWithSpaces()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());

    BlastSearchDialog dialog;
    auto * queries = dialog.findChild<QTableWidget *>("blastQueriesTableWidget");
    auto * run = dialog.findChild<QPushButton *>("runBlastSearchButton");
    QVERIFY(queries && run);
    auto * item = dynamic_cast<TableWidgetItemName *>(queries->item(0, 2));
    QVERIFY(item);
    BlastQuery * query = item->getQuery();
    const int hitCount = query->hitCount();
    QVERIFY(hitCount > 0);

    //The third name is the same as the second after cleaning, so nothing should
    //change.  The last is the same as another query's name after cleaning.
    const QList<QPair<QString, QString> > names = {{"plain", "plain"}, {"two words", "two_words"},
                                                   {"two words.", "two_words"}, {"query2.", "query2_2"}};
    for (const QPair<QString, QString> & name : names)
    {
        item->setText(name.first);
        QCOMPARE(query->getName(), name.second);
        QCOMPARE(item->text(), name.second);
    }

    item->setText("two words");
    run->click();
    QTRY_VERIFY_WITH_TIMEOUT(dialog.findChild<MyProgressDialog *>() == 0, 30000);
    QCOMPARE(query->getName(), QString("two_words"));
    QCOMPARE(query->hitCount(), hitCount);
}

//If the database can't be built for an automatic search (using --query), there
//should be one error, and the BLAST dialog should then start at step 1.
void BandageTests::blastFailedAutoSearch()
{
    createGlobals();
    QTemporaryFile graph(QDir::tempPath() + "/XXXXXX.gfa");
    QVERIFY(graph.open());
    graph.write("S\t1\t*\tLN:i:1000\nS\t2\t*\tLN:i:1000\nL\t1\t+\t2\t+\t0M\n");
    graph.close();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(graph.fileName()));
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));

    QStringList messages;
    QTimer dismissMessages;
    connect(&dismissMessages, &QTimer::timeout, this, [&messages]()
    {
        if (auto * box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
        {
            messages << box->text();
            box->accept();
        }
    });
    dismissMessages.start(10);

    {
        BlastSearchDialog autoSearch(0, testDirectory + "test_query_paths.fasta");
    }
    QCOMPARE(messages, QStringList("Cannot build the BLAST database as this graph contains no sequences"));

    BlastSearchDialog dialog;
    auto * build = dialog.findChild<QPushButton *>("buildBlastDatabaseButton");
    auto * load = dialog.findChild<QPushButton *>("loadQueriesFromFastaButton");
    auto * run = dialog.findChild<QPushButton *>("runBlastSearchButton");
    QVERIFY(build && load && run);
    QVERIFY(build->isEnabled());
    QVERIFY(!load->isEnabled());
    QVERIFY(!run->isEnabled());
}

//Clearing a query should close the dialog showing its paths, but not one showing
//the paths of another query.
void BandageTests::blastPathsDialogAfterClearing()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());

    BlastSearchDialog dialog;
    dialog.show();
    auto * queries = dialog.findChild<QTableWidget *>("blastQueriesTableWidget");
    auto * clear = dialog.findChild<QPushButton *>("clearSelectedQueriesButton");
    QVERIFY(queries && clear);

    auto * paths = qobject_cast<QPushButton *>(queries->cellWidget(0, 7));
    QVERIFY(paths);
    paths->click();
    QVERIFY(dialog.findChild<QueryPathsDialog *>());

    queries->selectRow(1);
    QVERIFY(clear->isEnabled());
    clear->click();
    QCOMPARE(queries->rowCount(), 6);
    QVERIFY(!clear->isEnabled());
    QVERIFY(dialog.findChild<QueryPathsDialog *>());
    QVERIFY(g_memory->queryPathDialogIsVisible);

    queries->selectRow(0);
    clear->click();
    QCOMPARE(queries->rowCount(), 5);
    QVERIFY(!dialog.findChild<QueryPathsDialog *>());
    QVERIFY(!g_memory->queryPathDialogIsVisible);
}

//An open paths dialog should show its query's new name after a rename, and not
//change when a different query is renamed.
void BandageTests::blastPathsDialogAfterRename()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());

    BlastSearchDialog dialog;
    auto * queries = dialog.findChild<QTableWidget *>("blastQueriesTableWidget");
    QVERIFY(queries);
    auto * paths = qobject_cast<QPushButton *>(queries->cellWidget(0, 7));
    QVERIFY(paths);
    paths->click();
    auto * pathsDialog = dialog.findChild<QueryPathsDialog *>();
    QVERIFY(pathsDialog);
    auto * label = pathsDialog->findChild<QLabel *>("queryLabel");
    QVERIFY(label);

    const QString before = label->text();
    QVERIFY(before.startsWith("Query name: query1 "));
    queries->item(1, 2)->setText("other");
    QCOMPARE(label->text(), before);

    queries->item(0, 2)->setText("new name");
    QCOMPARE(label->text(), QString(before).replace("query1", "new_name"));
}

void BandageTests::blastSearchFilters()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));
    g_settings->blastQueryFilename = testDirectory + "test_queries2.fasta";
    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));

    //First do the search with no filters
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    int unfilteredHitCount = g_blastSearch->m_allHits.size();

    //Now filter by e-value.
    g_settings->blastEValueFilter.on = true;
    g_settings->blastEValueFilter = SciNot(1.0, -5);
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    QCOMPARE(g_blastSearch->m_allHits.size(), 14);
    QCOMPARE(g_blastSearch->m_allHits.size() < unfilteredHitCount, true);

    //Now add a bit score filter.
    g_settings->blastBitScoreFilter.on = true;
    g_settings->blastBitScoreFilter = 100.0;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    QCOMPARE(g_blastSearch->m_allHits.size(), 9);

    //Now add an alignment length filter.
    g_settings->blastAlignmentLengthFilter.on = true;
    g_settings->blastAlignmentLengthFilter = 100;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    QCOMPARE(g_blastSearch->m_allHits.size(), 8);

    //Now add an identity filter.
    g_settings->blastIdentityFilter.on = true;
    g_settings->blastIdentityFilter = 50.0;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    QCOMPARE(g_blastSearch->m_allHits.size(), 7);

    //Now add a query coverage filter.
    g_settings->blastQueryCoverageFilter.on = true;
    g_settings->blastQueryCoverageFilter = 90.0;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    QCOMPARE(g_blastSearch->m_allHits.size(), 5);
}



void BandageTests::graphScope()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));

    QString errorTitle;
    QString errorMessage;
    int drawnNodes;
    std::vector<DeBruijnNode *> startingNodes;

    g_settings->graphScope = WHOLE_GRAPH;
    g_settings->nodeDistance = 0;
    g_settings->doubleMode = false;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 44);

    g_settings->graphScope = WHOLE_GRAPH;
    g_settings->nodeDistance = 0;
    g_settings->doubleMode = true;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 88);

    g_settings->graphScope = AROUND_NODE;
    g_settings->startingNodes = "1";
    g_settings->nodeDistance = 0;
    g_settings->doubleMode = false;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 1);

    g_settings->graphScope = AROUND_NODE;
    g_settings->startingNodes = "1";
    g_settings->nodeDistance = 0;
    g_settings->doubleMode = true;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 2);

    g_settings->graphScope = AROUND_NODE;
    g_settings->startingNodes = "1+";
    g_settings->nodeDistance = 0;
    g_settings->doubleMode = true;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 1);

    g_settings->graphScope = AROUND_NODE;
    g_settings->startingNodes = "1";
    g_settings->nodeDistance = 1;
    g_settings->doubleMode = false;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 3);

    g_settings->graphScope = AROUND_NODE;
    g_settings->startingNodes = "1";
    g_settings->nodeDistance = 2;
    g_settings->doubleMode = false;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 10);

    g_settings->graphScope = DEPTH_RANGE;
    g_settings->nodeDistance = 0;
    g_settings->doubleMode = false;
    g_settings->minDepthRange = 0.0;
    g_settings->maxDepthRange = 211.0;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 43);

    g_settings->graphScope = DEPTH_RANGE;
    g_settings->nodeDistance = 10;
    g_settings->doubleMode = false;
    g_settings->minDepthRange = 0.0;
    g_settings->maxDepthRange = 211.0;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 43);

    g_settings->graphScope = DEPTH_RANGE;
    g_settings->nodeDistance = 0;
    g_settings->doubleMode = false;
    g_settings->minDepthRange = 211.0;
    g_settings->maxDepthRange = 1000.0;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 1);

    g_settings->graphScope = DEPTH_RANGE;
    g_settings->nodeDistance = 0;
    g_settings->doubleMode = false;
    g_settings->minDepthRange = 40.0;
    g_settings->maxDepthRange = 211.0;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 42);

    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));

    g_settings->blastQueryFilename = testDirectory + "test_queries1.fasta";
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());

    g_settings->graphScope = AROUND_BLAST_HITS;
    g_settings->nodeDistance = 0;
    g_settings->doubleMode = false;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "all");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 1);

    g_settings->graphScope = AROUND_BLAST_HITS;
    g_settings->nodeDistance = 1;
    g_settings->doubleMode = false;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "all");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 3);

    g_settings->graphScope = AROUND_BLAST_HITS;
    g_settings->nodeDistance = 2;
    g_settings->doubleMode = false;
    startingNodes = g_assemblyGraph->getStartingNodes(&errorTitle, &errorMessage, g_settings->doubleMode, g_settings->startingNodes, "all");
    g_assemblyGraph->buildOgdfGraphFromNodesAndEdges(startingNodes, g_settings->nodeDistance);
    g_assemblyGraph->layoutGraph();
    drawnNodes = g_assemblyGraph->getDrawnNodeCount();
    QCOMPARE(drawnNodes, 9);
}

void BandageTests::commandLineAntialiasing()
{
    // As at startup, the view exists before command-line settings are parsed.
    createGlobals();
    QVERIFY(g_graphicsView->renderHints().testFlag(QPainter::Antialiasing));
    parseSettings({"--noaa"});
    MainWindow window;
    auto releaseView = qScopeGuard([]() {g_graphicsView->setParent(nullptr);});
    QVERIFY(!g_graphicsView->renderHints().testFlag(QPainter::Antialiasing));
    QVERIFY(!g_graphicsView->renderHints().testFlag(QPainter::TextAntialiasing));
}

void BandageTests::commandLineSettings()
{
    createGlobals();
    QStringList commandLineSettings;

    commandLineSettings = QString("--scope entire").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->graphScope, WHOLE_GRAPH);

    commandLineSettings = QString("--scope aroundnodes").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->graphScope, AROUND_NODE);

    commandLineSettings = QString("--scope aroundblast").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->graphScope, AROUND_BLAST_HITS);

    commandLineSettings = QString("--scope depthrange").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->graphScope, DEPTH_RANGE);

    commandLineSettings = QString("--nodes 5+").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->startingNodes, QString("5+"));

    commandLineSettings = QString("--nodes 1,2,3").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->startingNodes, QString("1,2,3"));

    QCOMPARE(g_settings->startingNodesExactMatch, true);
    commandLineSettings = QString("--partial").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->startingNodesExactMatch, false);

    commandLineSettings = QString("--distance 12").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->nodeDistance.val, 12);

    commandLineSettings = QString("--mindepth 1.2").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->minDepthRange.val, 1.2);

    commandLineSettings = QString("--maxdepth 2.1").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->maxDepthRange.val, 2.1);

    QCOMPARE(g_settings->doubleMode, false);
    QCOMPARE(g_settings->doubleModeNodeSeparation.val, 2.0);
    commandLineSettings = QString("--double --doubsep 3.5").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->doubleMode, true);
    QCOMPARE(g_settings->doubleModeNodeSeparation.val, 3.5);

    QCOMPARE(g_settings->nodeLengthMode, AUTO_NODE_LENGTH);
    parseSettings({"--minnodlen", "12.5"});
    QCOMPARE(g_settings->minimumNodeLength.val, 12.5);
    QCOMPARE(g_settings->nodeLengthMode, AUTO_NODE_LENGTH);
    commandLineSettings = QString("--nodelen 10000.5").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->nodeLengthMode, MANUAL_NODE_LENGTH);
    QCOMPARE(g_settings->manualNodeLengthPerMegabase.val, 10000.5);
    parseSettings({"--nodelen", "9e5"});
    QCOMPARE(g_settings->manualNodeLengthPerMegabase.val, 900000.0);

    commandLineSettings = QString("--iter 1").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->graphLayoutQuality.val, 1);

    commandLineSettings = QString("--nodewidth 4.2").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->averageNodeWidth.val, 4.2);

    commandLineSettings = QString("--depwidth 0.222").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->depthEffectOnWidth.val, 0.222);

    commandLineSettings = QString("--deppower 0.72").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->depthPower.val, 0.72);

    QCOMPARE(g_settings->displayNodeNames, false);
    commandLineSettings = QString("--names").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->displayNodeNames, true);

    QCOMPARE(g_settings->displayNodeLengths, false);
    commandLineSettings = QString("--lengths").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->displayNodeLengths, true);

    QCOMPARE(g_settings->displayNodeDepth, false);
    commandLineSettings = QString("--depth").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->displayNodeDepth, true);

    QCOMPARE(g_settings->displayBlastHits, false);
    commandLineSettings = QString("--blasthits").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->displayBlastHits, true);

    commandLineSettings = QString("--fontsize 5").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->labelFont.pointSize(), 5);

    commandLineSettings = QString("--edgecol #00ff00").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->edgeColour.name(), QString("#00ff00"));

    commandLineSettings = QString("--edgewidth 5.5").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->edgeWidth.val, 5.5);

    commandLineSettings = QString("--outcol #ff0000").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->outlineColour.name(), QString("#ff0000"));

    commandLineSettings = QString("--outline 0.123").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->outlineThickness.val, 0.123);

    commandLineSettings = QString("--selcol tomato").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->selectionColour.name(), QString("#ff6347"));

    QCOMPARE(g_settings->antialiasing, true);
    commandLineSettings = QString("--noaa").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->antialiasing, false);

    commandLineSettings = QString("--textcol #550000ff").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->textColour.name(), QString("#0000ff"));
    QCOMPARE(g_settings->textColour.alpha(), 85);

    commandLineSettings = QString("--toutcol steelblue").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(getColourName(g_settings->textOutlineColour), QString("steelblue"));

    commandLineSettings = QString("--toutline 0.321").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->textOutlineThickness.val, 0.321);

    QCOMPARE(g_settings->positionTextNodeCentre, false);
    commandLineSettings = QString("--centre").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->positionTextNodeCentre, true);

    commandLineSettings = QString("--colour random").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->nodeColourScheme, RANDOM_COLOURS);

    commandLineSettings = QString("--colour uniform").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->nodeColourScheme, UNIFORM_COLOURS);

    commandLineSettings = QString("--colour depth").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->nodeColourScheme, DEPTH_COLOUR);

    commandLineSettings = QString("--colour blastsolid").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->nodeColourScheme, BLAST_HITS_SOLID_COLOUR);

    commandLineSettings = QString("--colour blastrainbow").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->nodeColourScheme, BLAST_HITS_RAINBOW_COLOUR);

    commandLineSettings = QString("--ransatpos 12").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->randomColourPositiveSaturation.val, 12);

    commandLineSettings = QString("--ransatneg 23").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->randomColourNegativeSaturation.val, 23);

    commandLineSettings = QString("--ranligpos 34").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->randomColourPositiveLightness.val, 34);

    commandLineSettings = QString("--ranligneg 45").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->randomColourNegativeLightness.val, 45);

    commandLineSettings = QString("--ranopapos 56").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->randomColourPositiveOpacity.val, 56);

    commandLineSettings = QString("--ranopaneg 67").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->randomColourNegativeOpacity.val, 67);

    commandLineSettings = QString("--unicolpos springgreen").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(getColourName(g_settings->uniformPositiveNodeColour), QString("springgreen"));

    commandLineSettings = QString("--unicolneg teal").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(getColourName(g_settings->uniformNegativeNodeColour), QString("teal"));

    commandLineSettings = QString("--unicolspe papayawhip").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(getColourName(g_settings->uniformNodeSpecialColour), QString("papayawhip"));

    commandLineSettings = QString("--depcollow mediumorchid").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(getColourName(g_settings->lowDepthColour), QString("mediumorchid"));

    commandLineSettings = QString("--depcolhi linen").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(getColourName(g_settings->highDepthColour), QString("linen"));

    QCOMPARE(g_settings->autoDepthValue, true);
    commandLineSettings = QString("--depvallow 56.7").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->lowDepthValue.val, 56.7);
    QCOMPARE(g_settings->autoDepthValue, false);

    commandLineSettings = QString("--depvalhi 67.8").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->highDepthValue.val, 67.8);

    commandLineSettings = QString("--depvalhi 67.8").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->highDepthValue.val, 67.8);

    commandLineSettings = QString("--query queries.fasta").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->blastQueryFilename, QString("queries.fasta"));

    commandLineSettings = QString("--blastp --abc").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->blastSearchParameters, QString("--abc"));

    QCOMPARE(g_settings->blastAlignmentLengthFilter.on, false);
    commandLineSettings = QString("--alfilter 543").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->blastAlignmentLengthFilter.on, true);
    QCOMPARE(g_settings->blastAlignmentLengthFilter.val, 543);

    QCOMPARE(g_settings->blastQueryCoverageFilter.on, false);
    commandLineSettings = QString("--qcfilter 67.8").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->blastQueryCoverageFilter.on, true);
    QCOMPARE(g_settings->blastQueryCoverageFilter.val, 67.8);

    QCOMPARE(g_settings->blastIdentityFilter.on, false);
    commandLineSettings = QString("--ifilter 12.3").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->blastIdentityFilter.on, true);
    QCOMPARE(g_settings->blastIdentityFilter.val, 12.3);

    QCOMPARE(g_settings->blastEValueFilter.on, false);
    commandLineSettings = QString("--evfilter 8.5e-14").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->blastEValueFilter.on, true);
    QCOMPARE(g_settings->blastEValueFilter.val, SciNot(8.5, -14));
    QCOMPARE(g_settings->blastEValueFilter.val.getCoefficient(), 8.5);
    QCOMPARE(g_settings->blastEValueFilter.val.getExponent(), -14);

    QCOMPARE(g_settings->blastBitScoreFilter.on, false);
    commandLineSettings = QString("--bsfilter 1234.5").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->blastBitScoreFilter.on, true);
    QCOMPARE(g_settings->blastBitScoreFilter.val, 1234.5);

    commandLineSettings = QString("--pathnodes 3").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->maxQueryPathNodes.val, 3);

    commandLineSettings = QString("--minpatcov 0.543").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->minQueryCoveredByPath.val, 0.543);

    commandLineSettings = QString("--minhitcov 0.654").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->minQueryCoveredByHits.val, 0.654);
    QCOMPARE(g_settings->minQueryCoveredByHits.on, true);

    commandLineSettings = QString("--minhitcov off").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->minQueryCoveredByHits.on, false);

    commandLineSettings = QString("--minmeanid 0.765").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->minMeanHitIdentity.val, 0.765);
    QCOMPARE(g_settings->minMeanHitIdentity.on, true);

    commandLineSettings = QString("--minmeanid off").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->minMeanHitIdentity.on, false);

    commandLineSettings = QString("--minpatlen 0.97").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->minLengthPercentage.val, 0.97);
    QCOMPARE(g_settings->minLengthPercentage.on, true);

    commandLineSettings = QString("--minpatlen off").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->minLengthPercentage.on, false);

    commandLineSettings = QString("--maxpatlen 1.03").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->maxLengthPercentage.val, 1.03);
    QCOMPARE(g_settings->maxLengthPercentage.on, true);

    commandLineSettings = QString("--maxpatlen off").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->maxLengthPercentage.on, false);

    commandLineSettings = QString("--minlendis -1234").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->minLengthBaseDiscrepancy.val, -1234);
    QCOMPARE(g_settings->minLengthBaseDiscrepancy.on, true);

    commandLineSettings = QString("--minlendis off").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->minLengthBaseDiscrepancy.on, false);

    commandLineSettings = QString("--maxlendis 4321").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->maxLengthBaseDiscrepancy.val, 4321);
    QCOMPARE(g_settings->maxLengthBaseDiscrepancy.on, true);

    // Turning the maximum off allows a minimum above the previous maximum.
    commandLineSettings = QString("--minlendis 4322 --maxlendis off").split(" ");
    QStringList toValidate = commandLineSettings;
    QCOMPARE(checkForInvalidOrExcessSettings(&toValidate), QString());
    QVERIFY(g_settings->maxLengthBaseDiscrepancy.on);
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->maxLengthBaseDiscrepancy.on, false);

    commandLineSettings = QString("--maxevprod 4e-500").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->maxEValueProduct.val.getCoefficient(), 4.0);
    QCOMPARE(g_settings->maxEValueProduct.val.getExponent(), -500);
    QCOMPARE(g_settings->maxEValueProduct.on, true);

    commandLineSettings = QString("--maxevprod off").split(" ");
    parseSettings(commandLineSettings);
    QCOMPARE(g_settings->maxEValueProduct.on, false);
}


void BandageTests::scientificNotationOptions()
{
    createGlobals();
    QStringList options{"--evfilter", "8.5E-14", "--maxevprod", "4E-500"};
    QStringList toValidate = options;
    QCOMPARE(checkForInvalidOrExcessSettings(&toValidate), QString());
    parseSettings(options);
    QCOMPARE(g_settings->blastEValueFilter.val, SciNot(8.5, -14));
    QCOMPARE(g_settings->maxEValueProduct.val, SciNot(4.0, -500));
}


void BandageTests::sciNotComparisons()
{
    QVERIFY(!SciNot::isValidSciNotString("infe-10"));
    QVERIFY(!SciNot::isValidSciNotString("-infe-10"));

    SciNot sn01(1.0, 10);
    SciNot sn02(10.0, 9);
    SciNot sn03(0.1, 11);
    SciNot sn04(5.0, 10);
    SciNot sn05(-5.0, 15);
    SciNot sn06(-6.0, 15);
    SciNot sn07(-3.0, 3);
    SciNot sn08(-0.3, 4);
    SciNot sn09(-3.0, -3);
    SciNot sn10(-0.3, -2);
    SciNot sn11(1.4, 2);
    SciNot sn12("1.4e2");
    SciNot sn13("140");

    QCOMPARE(sn01 == sn02, true);
    QCOMPARE(sn01 == sn03, true);
    QCOMPARE(sn01 == sn03, true);
    QCOMPARE(sn01 >= sn03, true);
    QCOMPARE(sn01 <= sn03, true);
    QCOMPARE(sn01 != sn03, false);
    QCOMPARE(sn01 < sn04, true);
    QCOMPARE(sn01 <= sn04, true);
    QCOMPARE(sn01 > sn04, false);
    QCOMPARE(sn01 >= sn04, false);
    QCOMPARE(sn04 > sn05, true);
    QCOMPARE(sn04 < sn05, false);
    QCOMPARE(sn06 < sn05, true);
    QCOMPARE(sn06 <= sn05, true);
    QCOMPARE(sn06 > sn05, false);
    QCOMPARE(sn06 >= sn05, false);
    QCOMPARE(sn07 == sn08, true);
    QCOMPARE(sn07 != sn08, false);
    QCOMPARE(sn09 == sn10, true);
    QCOMPARE(sn09 != sn10, false);
    QCOMPARE(sn11 == sn12, true);
    QCOMPARE(sn11 == sn13, true);
    QCOMPARE(sn01.asString(true), QString("1e10"));
    QCOMPARE(sn01.asString(false), QString("1e10"));
    QCOMPARE(sn11.asString(true), QString("1.4e2"));
    QCOMPARE(sn11.asString(false), QString("140"));
}


void BandageTests::graphEdits()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));

    QCOMPARE(g_assemblyGraph->m_deBruijnGraphNodes.size(), 88);
    QCOMPARE(int(g_assemblyGraph->m_deBruijnGraphEdges.size()), 118);

    //Get the path sequence now to compare to the merged node sequence at the
    //end.
    QString pathStringFailure;
    Path path = Path::makeFromString("6+, 26+, 23+, 26+, 24+", false, &pathStringFailure);
    QByteArray pathSequence = path.getPathSequence();

    g_assemblyGraph->duplicateNodePair(g_assemblyGraph->m_deBruijnGraphNodes["26+"], 0);

    QCOMPARE(g_assemblyGraph->m_deBruijnGraphNodes.size(), 90);
    QCOMPARE(int(g_assemblyGraph->m_deBruijnGraphEdges.size()), 126);

    std::vector<DeBruijnEdge *> edgesToRemove;
    edgesToRemove.push_back(getEdgeFromNodeNames("26_copy+", "24+"));
    edgesToRemove.push_back(getEdgeFromNodeNames("6+", "26+"));
    edgesToRemove.push_back(getEdgeFromNodeNames("26+", "23+"));
    edgesToRemove.push_back(getEdgeFromNodeNames("23+", "26_copy+"));
    g_assemblyGraph->deleteEdges(&edgesToRemove);

    QCOMPARE(g_assemblyGraph->m_deBruijnGraphNodes.size(), 90);
    QCOMPARE(int(g_assemblyGraph->m_deBruijnGraphEdges.size()), 118);

    g_assemblyGraph->mergeAllPossible();

    QCOMPARE(g_assemblyGraph->m_deBruijnGraphNodes.size(), 82);
    QCOMPARE(int(g_assemblyGraph->m_deBruijnGraphEdges.size()), 110);

    DeBruijnNode * mergedNode = g_assemblyGraph->m_deBruijnGraphNodes["6_26_copy_23_26_24+"];
    QCOMPARE(pathSequence, mergedNode->getSequence());
}


//Saving a Velvet graph to GFA is a bit complex because the node sequence offset
//must be filled in.  This function tests aspects of that process.
void BandageTests::velvetToGfa()
{
    //First load the graph as a LastGraph and pull out some information and a
    //circular path sequence.
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "big_test.LastGraph"));

    int lastGraphNodeCount = g_assemblyGraph->m_nodeCount;
    int lastGraphEdgeCount= g_assemblyGraph->m_edgeCount;
    long long lastGraphTotalLength = g_assemblyGraph->m_totalLength;
    long long lastGraphShortestContig = g_assemblyGraph->m_shortestContig;
    long long lastGraphLongestContig = g_assemblyGraph->m_longestContig;

    QString pathStringFailure;
    Path lastGraphTestPath1 = Path::makeFromString("3176-, 3176+, 4125+, 3178-, 3283+, 3180+, 3177-", true, &pathStringFailure);
    Path lastGraphTestPath2 = Path::makeFromString("3368+, 3369+, 3230+, 3231+, 3370-, 3143+, 3144+, 3145+, 3240+, 3241+, 3788-, 3787-, 3231+, 3252+, 3241-, 3240-, 3145-, 4164-, 4220+, 3368-, 3367+", true, &pathStringFailure);
    QByteArray lastGraphTestPath1Sequence = lastGraphTestPath1.getPathSequence();
    QByteArray lastGraphTestPath2Sequence = lastGraphTestPath2.getPathSequence();

    //Now save the graph as a GFA and reload it and grab the same information.
    QTemporaryDir output;
    QVERIFY(output.isValid());
    const QString filename = output.filePath("graph.gfa");
    QCOMPARE(g_assemblyGraph->saveGraphToGfa(filename), QString());
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(filename));

    int gfaNodeCount = g_assemblyGraph->m_nodeCount;
    int gfaEdgeCount= g_assemblyGraph->m_edgeCount;
    long long gfaTotalLength = g_assemblyGraph->m_totalLength;
    long long gfaShortestContig = g_assemblyGraph->m_shortestContig;
    long long gfaLongestContig = g_assemblyGraph->m_longestContig;

    Path gfaTestPath1 = Path::makeFromString("3176-, 3176+, 4125+, 3178-, 3283+, 3180+, 3177-", true, &pathStringFailure);
    Path gfaTestPath2 = Path::makeFromString("3368+, 3369+, 3230+, 3231+, 3370-, 3143+, 3144+, 3145+, 3240+, 3241+, 3788-, 3787-, 3231+, 3252+, 3241-, 3240-, 3145-, 4164-, 4220+, 3368-, 3367+", true, &pathStringFailure);
    QByteArray gfaTestPath1Sequence = gfaTestPath1.getPathSequence();
    QByteArray gfaTestPath2Sequence = gfaTestPath2.getPathSequence();

    //Now we compare the LastGraph info to the GFA info to make sure they are
    //the same (or appropriately different).  The k-mer size for this graph is
    //51, so we expect each node to get 50 base pairs longer.
    QCOMPARE(lastGraphNodeCount, gfaNodeCount);
    QCOMPARE(lastGraphEdgeCount, gfaEdgeCount);
    QCOMPARE(lastGraphTotalLength + 50 * lastGraphNodeCount, gfaTotalLength);
    QCOMPARE(lastGraphShortestContig + 50, gfaShortestContig);
    QCOMPARE(lastGraphLongestContig + 50, gfaLongestContig);
    QCOMPARE(lastGraphTestPath1Sequence, gfaTestPath1Sequence);
    QCOMPARE(lastGraphTestPath2Sequence, gfaTestPath2Sequence);
}


void BandageTests::spadesToGfa()
{
    //First load the graph as a FASTG and pull out some information and a
    //path sequence.
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));

    int fastgNodeCount = g_assemblyGraph->m_nodeCount;
    int fastgEdgeCount= g_assemblyGraph->m_edgeCount;
    long long fastgTotalLength = g_assemblyGraph->m_totalLength;
    long long fastgShortestContig = g_assemblyGraph->m_shortestContig;
    long long fastgLongestContig = g_assemblyGraph->m_longestContig;

    QString pathStringFailure;
    Path fastgTestPath1 = Path::makeFromString("24+, 14+, 39-, 43-, 42-, 2-, 4+, 33+, 35-, 31-, 44-, 27+, 9-, 28-, 44+, 31+, 36+", false, &pathStringFailure);
    Path fastgTestPath2 = Path::makeFromString("16+, 7+, 13+, 37+, 41-, 40-, 42+, 43+, 39+, 14-, 22-, 20+, 7-, 25-, 32-, 38+, 3-", false, &pathStringFailure);
    QByteArray fastgTestPath1Sequence = fastgTestPath1.getPathSequence();
    QByteArray fastgTestPath2Sequence = fastgTestPath2.getPathSequence();

    //Now save the graph as a GFA and reload it and grab the same information.
    QTemporaryDir output;
    QVERIFY(output.isValid());
    const QString filename = output.filePath("graph.gfa");
    QCOMPARE(g_assemblyGraph->saveGraphToGfa(filename), QString());
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(filename));

    int gfaNodeCount = g_assemblyGraph->m_nodeCount;
    int gfaEdgeCount= g_assemblyGraph->m_edgeCount;
    long long gfaTotalLength = g_assemblyGraph->m_totalLength;
    long long gfaShortestContig = g_assemblyGraph->m_shortestContig;
    long long gfaLongestContig = g_assemblyGraph->m_longestContig;

    Path gfaTestPath1 = Path::makeFromString("24+, 14+, 39-, 43-, 42-, 2-, 4+, 33+, 35-, 31-, 44-, 27+, 9-, 28-, 44+, 31+, 36+", false, &pathStringFailure);
    Path gfaTestPath2 = Path::makeFromString("16+, 7+, 13+, 37+, 41-, 40-, 42+, 43+, 39+, 14-, 22-, 20+, 7-, 25-, 32-, 38+, 3-", false, &pathStringFailure);
    QByteArray gfaTestPath1Sequence = gfaTestPath1.getPathSequence();
    QByteArray gfaTestPath2Sequence = gfaTestPath2.getPathSequence();

    //Now we compare the LastGraph info to the GFA info to make sure they are
    //the same (or appropriately different).  The k-mer size for this graph is
    //51, so we expect each node to get 50 base pairs longer.
    QCOMPARE(fastgNodeCount, gfaNodeCount);
    QCOMPARE(fastgEdgeCount, gfaEdgeCount);
    QCOMPARE(fastgTotalLength, gfaTotalLength);
    QCOMPARE(fastgShortestContig, gfaShortestContig);
    QCOMPARE(fastgLongestContig, gfaLongestContig);
    QCOMPARE(fastgTestPath1Sequence, gfaTestPath1Sequence);
    QCOMPARE(fastgTestPath2Sequence, gfaTestPath2Sequence);
}


void BandageTests::saveGfaWithoutSequence_data()
{
    QTest::addColumn<QByteArray>("depthTag");
    QTest::newRow("no depth") << QByteArray();
    QTest::newRow("depth") << QByteArray("\tDP:f:12.5");
    QTest::newRow("k-mer count") << QByteArray("\tKC:i:10000");
    QTest::newRow("read count") << QByteArray("\tRC:i:10000");
    QTest::newRow("fragment count") << QByteArray("\tFC:i:10000");
}


void BandageTests::saveGfaWithoutSequence()
{
    QFETCH(QByteArray, depthTag);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QByteArray segment = "S\tB8go\t*\tLN:i:800" + depthTag + "\n";
    QFile input(dir.filePath("input.gfa"));
    QVERIFY(input.open(QIODevice::WriteOnly));
    QCOMPARE(input.write(segment), segment.size());
    input.close();

    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(input.fileName()));
    QFile output(dir.filePath("output.gfa"));
    QCOMPARE(g_assemblyGraph->saveGraphToGfa(output.fileName()), QString());
    QVERIFY(output.open(QIODevice::ReadOnly | QIODevice::Text));
    QCOMPARE(output.readAll(), segment);
}


void BandageTests::mergeNodesOnGfa()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_plasmids.gfa"));

    DeBruijnNode * node6Plus = g_assemblyGraph->m_deBruijnGraphNodes["6+"];
    DeBruijnNode * node280Plus = g_assemblyGraph->m_deBruijnGraphNodes["280+"];
    DeBruijnNode * node232Minus = g_assemblyGraph->m_deBruijnGraphNodes["232-"];
    DeBruijnNode * node333Plus = g_assemblyGraph->m_deBruijnGraphNodes["333+"];
    DeBruijnNode * node289Plus = g_assemblyGraph->m_deBruijnGraphNodes["289+"];
    DeBruijnNode * node283Plus = g_assemblyGraph->m_deBruijnGraphNodes["283+"];
    DeBruijnNode * node277Plus = g_assemblyGraph->m_deBruijnGraphNodes["277+"];
    DeBruijnNode * node297Plus = g_assemblyGraph->m_deBruijnGraphNodes["297+"];
    DeBruijnNode * node282Plus = g_assemblyGraph->m_deBruijnGraphNodes["282+"];

    //Create a path before merging the nodes.
    QString pathStringFailure;
    Path testPath1 = Path::makeFromString("6+, 280+, 232-, 333+, 289+, 283+", true, &pathStringFailure);
    QByteArray path1Sequence = testPath1.getPathSequence();

    int path1Length = testPath1.getLength();
    int nodeTotalLength = node6Plus->getLength() + node280Plus->getLength() + node232Minus->getLength() +
            node333Plus->getLength() + node289Plus->getLength() + node283Plus->getLength();

    //The k-mer size in this test is 81, so the path should remove all of those overlaps.
    QCOMPARE(path1Length, nodeTotalLength - 6 * 81);

    //Now remove excess nodes.
    std::vector<DeBruijnNode*> nodesToDelete;
    nodesToDelete.push_back(node277Plus);
    nodesToDelete.push_back(node297Plus);
    nodesToDelete.push_back(node282Plus);
    g_assemblyGraph->deleteNodes(&nodesToDelete);

    //There should now be six nodes in the graph (plus complements).
    QCOMPARE(12, g_assemblyGraph->m_deBruijnGraphNodes.size());

    //After a merge, there should be only one node (and its complement).
    g_assemblyGraph->mergeAllPossible();
    QCOMPARE(2, g_assemblyGraph->m_deBruijnGraphNodes.size());

    //That last node should have a length of its six constituent nodes, minus
    //the overlaps.
    DeBruijnNode * lastNode = g_assemblyGraph->m_deBruijnGraphNodes.first();
    QCOMPARE(lastNode->getLength(), nodeTotalLength - 5 * 81);

    //If we make a circular path with this node, its length should be equal to
    //the length of the path made before.
    Path testPath2 = Path::makeFromString(lastNode->getName(), true, &pathStringFailure);
    QCOMPARE(path1Length, testPath2.getLength());

    //The sequence of this second path should also match the sequence of the
    //first path.
    QByteArray path2Sequence = testPath2.getPathSequence();
    QCOMPARE(doCircularSequencesMatch(path1Sequence, path2Sequence), true);
}



void BandageTests::mergeHairpins_data()
{
    QTest::addColumn<QByteArray>("gfa");
    QTest::addColumn<bool>("doubleMode");
    QTest::addColumn<bool>("mergeAll");
    // A negative overlap means there is no hairpin at that end.
    QTest::addColumn<int>("startOverlap");
    QTest::addColumn<int>("endOverlap");

    const QByteArray chain = "S\t1\tACTAGCTACC\nS\t2\tGTGATCGACT\nL\t1\t+\t2\t+\t0M\n";
    const QByteArray end = chain + "L\t2\t+\t2\t-\t0M\n";
    QTest::newRow("end") << end << false << false << -1 << 0;
    QTest::newRow("end double") << end << true << true << -1 << 0;
    QTest::newRow("start") << chain + "L\t1\t-\t1\t+\t0M\n" << false << true << 0 << -1;

    // The path traverses node 2 backwards, so its start becomes the merged end.
    const QByteArray both = "S\t1\tATGGA\nS\t2\tACGTA\nL\t1\t+\t2\t-\t0M\n"
                            "L\t1\t-\t1\t+\t2M\nL\t2\t-\t2\t+\t4M\n";
    QTest::newRow("both reversed") << both << true << false << 2 << 4;
}

void BandageTests::mergeHairpins()
{
    QFETCH(QByteArray, gfa);
    QFETCH(bool, doubleMode);
    QFETCH(bool, mergeAll);
    QFETCH(int, startOverlap);
    QFETCH(int, endOverlap);
    createGlobals();
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QFile input(dir.filePath("input.gfa"));
    QVERIFY(input.open(QIODevice::WriteOnly));
    QCOMPARE(input.write(gfa), gfa.size());
    input.close();

    auto & graph = *g_assemblyGraph;
    const auto & nodes = graph.m_deBruijnGraphNodes;
    QVERIFY(graph.loadGraphFromFile(input.fileName()));
    g_settings->doubleMode = doubleMode;
    graph.buildOgdfGraphFromNodesAndEdges({}, 0);
    graph.layoutGraph();
    MyGraphicsScene scene;
    graph.addGraphicsItemsToScene(&scene);
    if (mergeAll)
        QCOMPARE(graph.mergeAllPossible(&scene), 1);
    else
        QVERIFY(graph.mergeNodes({nodes.value("1+"), nodes.value("2+")}, &scene, true));

    const int hairpins = (startOverlap >= 0) + (endOverlap >= 0);
    QCOMPARE(graph.m_deBruijnGraphEdges.size(), hairpins);
    QCOMPARE(scene.items().size(), hairpins + (doubleMode ? 2 : 1));
    for (auto * edge : graph.m_deBruijnGraphEdges)
    {
        auto * item = edge->getGraphicsItemEdge();
        QVERIFY(item && item->scene() == &scene);
        QVERIFY(!item->path().isEmpty());
        // The path must already match the final strand positions before any drag.
        QCOMPARE(item->path(), GraphicsItemEdge(edge).path());
    }

    const QString output = dir.filePath("merged.gfa");
    QCOMPARE(graph.saveGraphToGfa(output), QString());
    scene.clear();
    graph.cleanUp();
    QVERIFY(graph.loadGraphFromFile(output));
    QCOMPARE(nodes.size(), 2);
    QCOMPARE(graph.m_deBruijnGraphEdges.size(), hairpins);
    for (bool start : {true, false})
    {
        auto * edge = start ? getEdgeFromNodeNames("1_2-", "1_2+")
                            : getEdgeFromNodeNames("1_2+", "1_2-");
        const int overlap = start ? startOverlap : endOverlap;
        QCOMPARE(edge != nullptr, overlap >= 0);
        if (edge)
        {
            QVERIFY(edge->isOwnReverseComplement());
            QCOMPARE(edge->getOverlap(), overlap);
            QCOMPARE(edge->getOverlapType(), EXACT_OVERLAP);
        }
    }
}

void BandageTests::hairpinBlocksMerge()
{
    createGlobals();
    QTemporaryFile input(QDir::tempPath() + "/XXXXXX.gfa");
    QVERIFY(input.open());
    input.write("S\t1\tACTAGCTACC\nS\t2\tGTGATCGACT\n"
                "L\t2\t+\t2\t-\t0M\nL\t2\t+\t1\t+\t0M\n");
    input.close();
    auto & graph = *g_assemblyGraph;
    QVERIFY(graph.loadGraphFromFile(input.fileName()));
    const auto & nodes = graph.m_deBruijnGraphNodes;
    // The hairpin and the link to 1 leave the same end of 2.
    QVERIFY(!graph.mergeNodes({nodes.value("1+"), nodes.value("2+")}, nullptr, true));
    QCOMPARE(graph.mergeAllPossible(), 0);
    QCOMPARE(nodes.size(), 4);
    QCOMPARE(graph.m_deBruijnGraphEdges.size(), 3);
    QVERIFY(getEdgeFromNodeNames("2+", "2-"));
    QVERIFY(getEdgeFromNodeNames("2+", "1+"));
    QVERIFY(getEdgeFromNodeNames("1-", "2-"));
}

void BandageTests::changeNodeNames()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));

    DeBruijnNode * node6Plus = g_assemblyGraph->m_deBruijnGraphNodes["6+"];
    DeBruijnNode * node6Minus = g_assemblyGraph->m_deBruijnGraphNodes["6-"];
    int nodeCountBefore = g_assemblyGraph->m_deBruijnGraphNodes.size();

    g_assemblyGraph->changeNodeName("6", "12345");

    DeBruijnNode * node12345Plus = g_assemblyGraph->m_deBruijnGraphNodes["12345+"];
    DeBruijnNode * node12345Minus = g_assemblyGraph->m_deBruijnGraphNodes["12345-"];
    int nodeCountAfter = g_assemblyGraph->m_deBruijnGraphNodes.size();

    QCOMPARE(node6Plus, node12345Plus);
    QCOMPARE(node6Minus, node12345Minus);
    QCOMPARE(nodeCountBefore, nodeCountAfter);
}

void BandageTests::changeNodeDepths()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));

    DeBruijnNode * node6Plus = g_assemblyGraph->m_deBruijnGraphNodes["6+"];
    DeBruijnNode * node6Minus = g_assemblyGraph->m_deBruijnGraphNodes["6-"];
    DeBruijnNode * node7Plus = g_assemblyGraph->m_deBruijnGraphNodes["7+"];
    DeBruijnNode * node7Minus = g_assemblyGraph->m_deBruijnGraphNodes["7-"];

    std::vector<DeBruijnNode *> nodes;
    nodes.push_back(node6Plus);
    nodes.push_back(node7Plus);

    //Complementary pairs should have the same depth.
    QCOMPARE(node6Plus->getDepth(), node6Minus->getDepth());
    QCOMPARE(node7Plus->getDepth(), node7Minus->getDepth());

    g_assemblyGraph->changeNodeDepth(&nodes, 0.5);

    //Check to make sure the change worked.
    QCOMPARE(0.5, node6Plus->getDepth());
    QCOMPARE(0.5, node6Minus->getDepth());
    QCOMPARE(0.5, node7Plus->getDepth());
    QCOMPARE(0.5, node7Minus->getDepth());
}

void BandageTests::blastQueryPaths()
{
    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test_query_paths.gfa"));

    Settings defaultSettings;
    g_settings->blastQueryFilename = testDirectory + "test_query_paths.fasta";
    defaultSettings.blastQueryFilename = testDirectory + "test_query_paths.fasta";

    QVERIFY(g_blastSearch->createTempDirectory(QDir::tempPath()));

    //Now filter by e-value to get only strong hits and do the BLAST search.
    g_settings->blastEValueFilter.on = true;
    g_settings->blastEValueFilter = SciNot(1.0, -5);

    QList<BlastQueryPath> query1Paths;
    QList<BlastQueryPath> query2Paths;
    QList<BlastQueryPath> query3Paths;
    QList<BlastQueryPath> query4Paths;
    QList<BlastQueryPath> query5Paths;
    QList<BlastQueryPath> query6Paths;
    QList<BlastQueryPath> query7Paths;

    //With the default settings, queries 1 to 5 should each have one path and
    //queries 6 and 7 should have 0 (because of their large inserts).
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    QCOMPARE(g_blastSearch->m_blastQueries.m_queries.size(), 7);
    query1Paths = g_blastSearch->m_blastQueries.m_queries[0]->getPaths();
    query2Paths = g_blastSearch->m_blastQueries.m_queries[1]->getPaths();
    query3Paths = g_blastSearch->m_blastQueries.m_queries[2]->getPaths();
    query4Paths = g_blastSearch->m_blastQueries.m_queries[3]->getPaths();
    query5Paths = g_blastSearch->m_blastQueries.m_queries[4]->getPaths();
    query6Paths = g_blastSearch->m_blastQueries.m_queries[5]->getPaths();
    query7Paths = g_blastSearch->m_blastQueries.m_queries[6]->getPaths();
    QCOMPARE(query1Paths.size(), 1);
    QCOMPARE(query2Paths.size(), 1);
    QCOMPARE(query3Paths.size(), 1);
    QCOMPARE(query4Paths.size(), 1);
    QCOMPARE(query5Paths.size(), 1);
    QCOMPARE(query6Paths.size(), 0);
    QCOMPARE(query7Paths.size(), 0);

    //query2 has a mean hit identity of 0.98.
    g_settings->minMeanHitIdentity.on = true;
    g_settings->minMeanHitIdentity = 0.979;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query2Paths = g_blastSearch->m_blastQueries.m_queries[1]->getPaths();
    QCOMPARE(query2Paths.size(), 1);
    g_settings->minMeanHitIdentity = 0.981;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query2Paths = g_blastSearch->m_blastQueries.m_queries[1]->getPaths();
    QCOMPARE(query2Paths.size(), 0);

    //Turning the filter off should make the path return.
    g_settings->minMeanHitIdentity.on = false;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query2Paths = g_blastSearch->m_blastQueries.m_queries[1]->getPaths();
    QCOMPARE(query2Paths.size(), 1);
    *g_settings = defaultSettings;

    //query3 has a length discrepancy of -20.
    g_settings->minLengthBaseDiscrepancy.on = true;
    g_settings->minLengthBaseDiscrepancy = -20;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query3Paths = g_blastSearch->m_blastQueries.m_queries[2]->getPaths();
    QCOMPARE(query3Paths.size(), 1);
    g_settings->minLengthBaseDiscrepancy = -19;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query3Paths = g_blastSearch->m_blastQueries.m_queries[2]->getPaths();
    QCOMPARE(query3Paths.size(), 0);

    //Turning the filter off should make the path return.
    g_settings->minLengthBaseDiscrepancy.on = false;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query3Paths = g_blastSearch->m_blastQueries.m_queries[2]->getPaths();
    QCOMPARE(query3Paths.size(), 1);
    *g_settings = defaultSettings;

    //query4 has a length discrepancy of +20.
    g_settings->maxLengthBaseDiscrepancy.on = true;
    g_settings->maxLengthBaseDiscrepancy = 20;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query4Paths = g_blastSearch->m_blastQueries.m_queries[3]->getPaths();
    QCOMPARE(query4Paths.size(), 1);
    g_settings->maxLengthBaseDiscrepancy = 19;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query4Paths = g_blastSearch->m_blastQueries.m_queries[3]->getPaths();
    QCOMPARE(query4Paths.size(), 0);

    //Turning the filter off should make the path return.
    g_settings->maxLengthBaseDiscrepancy.on = false;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query4Paths = g_blastSearch->m_blastQueries.m_queries[3]->getPaths();
    QCOMPARE(query4Paths.size(), 1);
    *g_settings = defaultSettings;

    //query5 has a path through 4 nodes.
    g_settings->maxQueryPathNodes = 4;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query5Paths = g_blastSearch->m_blastQueries.m_queries[4]->getPaths();
    QCOMPARE(query5Paths.size(), 1);
    g_settings->maxQueryPathNodes = 3;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query5Paths = g_blastSearch->m_blastQueries.m_queries[4]->getPaths();
    QCOMPARE(query5Paths.size(), 0);
    *g_settings = defaultSettings;

    //By turning off length restrictions, queries 6 and 7 should get path with
    //a large insert in the middle.
    g_settings->minLengthPercentage.on = false;
    g_settings->maxLengthPercentage.on = false;
    g_settings->minLengthBaseDiscrepancy.on = false;
    g_settings->maxLengthBaseDiscrepancy.on = false;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query6Paths = g_blastSearch->m_blastQueries.m_queries[5]->getPaths();
    query7Paths = g_blastSearch->m_blastQueries.m_queries[6]->getPaths();
    QCOMPARE(query6Paths.size(), 1);
    QCOMPARE(query7Paths.size(), 1);

    //Adjusting on the max length restriction can allow query 6 to get a path
    //and then query 7.
    g_settings->maxLengthBaseDiscrepancy.on = true;
    g_settings->maxLengthBaseDiscrepancy = 1999;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query6Paths = g_blastSearch->m_blastQueries.m_queries[5]->getPaths();
    query7Paths = g_blastSearch->m_blastQueries.m_queries[6]->getPaths();
    QCOMPARE(query6Paths.size(), 1);
    QCOMPARE(query7Paths.size(), 0);
    g_settings->maxLengthBaseDiscrepancy = 2000;
    QCOMPARE(g_blastSearch->doAutoBlastSearch(), QString());
    query6Paths = g_blastSearch->m_blastQueries.m_queries[5]->getPaths();
    query7Paths = g_blastSearch->m_blastQueries.m_queries[6]->getPaths();
    QCOMPARE(query6Paths.size(), 1);
    QCOMPARE(query7Paths.size(), 1);
}


void BandageTests::bandageInfo()
{
    int n50 = 0;
    int shortestNode = 0;
    int firstQuartile = 0;
    int median = 0;
    int thirdQuartile = 0;
    int longestNode = 0;
    int componentCount = 0;
    int largestComponentLength = 0;


    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.LastGraph"));
    g_assemblyGraph->getNodeStats(&n50, &shortestNode, &firstQuartile, &median, &thirdQuartile, &longestNode);
    g_assemblyGraph->getGraphComponentCountAndLargestComponentSize(&componentCount, &largestComponentLength);
    QCOMPARE(17, g_assemblyGraph->m_nodeCount);
    QCOMPARE(16, g_assemblyGraph->m_edgeCount);
    QCOMPARE(29939, g_assemblyGraph->m_totalLength);
    QCOMPARE(10, g_assemblyGraph->getDeadEndCount());
    QCOMPARE(2000, n50);
    QCOMPARE(59, shortestNode);
    QCOMPARE(2000, longestNode);
    QCOMPARE(1, componentCount);
    QCOMPARE(29939, largestComponentLength);

    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.fastg"));
    g_assemblyGraph->getNodeStats(&n50, &shortestNode, &firstQuartile, &median, &thirdQuartile, &longestNode);
    g_assemblyGraph->getGraphComponentCountAndLargestComponentSize(&componentCount, &largestComponentLength);
    QCOMPARE(44, g_assemblyGraph->m_nodeCount);
    QCOMPARE(59, g_assemblyGraph->m_edgeCount);
    QCOMPARE(214441, g_assemblyGraph->m_totalLength);
    QCOMPARE(0, g_assemblyGraph->getDeadEndCount());
    QCOMPARE(35628, n50);
    QCOMPARE(78, shortestNode);
    QCOMPARE(52213, longestNode);
    QCOMPARE(1, componentCount);
    QCOMPARE(214441, largestComponentLength);

    createGlobals();
    QVERIFY(g_assemblyGraph->loadGraphFromFile(testDirectory + "test.Trinity.fasta"));
    g_assemblyGraph->getNodeStats(&n50, &shortestNode, &firstQuartile, &median, &thirdQuartile, &longestNode);
    g_assemblyGraph->getGraphComponentCountAndLargestComponentSize(&componentCount, &largestComponentLength);
    QCOMPARE(149, g_assemblyGraph->getDeadEndCount());
    QCOMPARE(66, componentCount);
    QCOMPARE(9398, largestComponentLength);
}
















void BandageTests::createGlobals()
{
    g_settings.reset(new Settings());
    g_memory.reset(new Memory());
    g_blastSearch.reset(new BlastSearch());
    g_assemblyGraph.reset(new AssemblyGraph());
    delete g_graphicsView;
    g_graphicsView = new MyGraphicsView();
}

DeBruijnEdge * BandageTests::getEdgeFromNodeNames(QString startingNodeName,
                                                  QString endingNodeName)
{
    DeBruijnNode * startingNode = g_assemblyGraph->m_deBruijnGraphNodes[startingNodeName];
    DeBruijnNode * endingNode = g_assemblyGraph->m_deBruijnGraphNodes[endingNodeName];

    QPair<DeBruijnNode*, DeBruijnNode*> nodePair(startingNode, endingNode);

    if (g_assemblyGraph->m_deBruijnGraphEdges.contains(nodePair))
        return g_assemblyGraph->m_deBruijnGraphEdges[nodePair];
    else
        return 0;
}


//This function checks to see if two circular sequences match.  It needs to
//check each possible rotation, as well as reverse complements.
bool BandageTests::doCircularSequencesMatch(QByteArray s1, QByteArray s2)
{
    for (int i = 0; i < s1.length() - 1; ++i)
    {
        QByteArray rotatedS1 = s1.right(s1.length() - i) + s1.left(i);
        if (rotatedS1 == s2)
            return true;
    }

    //If the code got here, then all possible rotations of s1 failed to match
    //s2.  Now we try the reverse complement.
    QByteArray s1Rc = AssemblyGraph::getReverseComplement(s1);
    for (int i = 0; i < s1Rc.length() - 1; ++i)
    {
        QByteArray rotatedS1Rc = s1Rc.right(s1Rc.length() - i) + s1Rc.left(i);
        if (rotatedS1Rc == s2)
            return true;
    }

    return false;
}



int main(int argc, char *argv[])
{
    //Copies named after the BLAST tools report their location when invoked.
    if (argc > 1 && (qstrcmp(argv[1], "-in") == 0 || qstrcmp(argv[1], "-query") == 0))
    {
        QCoreApplication app(argc, argv);
        QFile marker(app.applicationFilePath() + ".ran");
        return marker.open(QIODevice::WriteOnly) ? 0 : 1;
    }

    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    app.setAttribute(Qt::AA_Use96Dpi);
    BandageTests tests;
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&tests, argc, argv);
}
#include "bandagetests.moc"
