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


#include "blastprograms.h"
#include "blastqueries.h"
#include <QDir>
#include <QProcess>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <QVersionNumber>
#include <algorithm>

//Read the current settings as Explorer may have started before BLAST was
//installed. RegGetValue expands environment variables in REG_EXPAND_SZ.
static QStringList windowsPath(HKEY hive, const wchar_t *key)
{
    wchar_t value[32768];
    DWORD bytes = sizeof(value);
    if (RegGetValueW(hive, key, L"Path", RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ,
                     nullptr, value, &bytes) != ERROR_SUCCESS)
        return {};

    QStringList paths;
    for (QString entry : QString::fromWCharArray(value).split(';', Qt::SkipEmptyParts))
    {
        entry = QDir::fromNativeSeparators(entry.trimmed().remove('"'));
        if (QDir::isAbsolutePath(entry))
            paths.append(entry);
    }
    return paths;
}
#endif

BlastPrograms::BlastPrograms(const QString &directory)
{
    //With an empty path list Qt searches the inherited PATH. An explicit
    //directory is exclusive, even if it only contains some of the tools.
    findMissing(directory.isEmpty() ? QStringList() : QStringList{directory});
}

void BlastPrograms::findMissing(const QStringList &paths)
{
    if (makeblastdb.isEmpty())
        makeblastdb = QStandardPaths::findExecutable("makeblastdb", paths);
    if (blastn.isEmpty())
        blastn = QStandardPaths::findExecutable("blastn", paths);
    if (tblastn.isEmpty())
        tblastn = QStandardPaths::findExecutable("tblastn", paths);
}

void BlastPrograms::checkStandardLocations()
{
    if (!makeblastdb.isEmpty() && !blastn.isEmpty() && !tblastn.isEmpty())
        return;

#ifdef Q_OS_WIN
    findMissing(windowsPath(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment"));
    findMissing(windowsPath(HKEY_CURRENT_USER, L"Environment"));

    //NCBI's installer uses a versioned folder such as NCBI/blast-2.17.0+.
    const QString root = qEnvironmentVariable("ProgramFiles");
    if (QDir::isAbsolutePath(root))
    {
        const QDir ncbi(QDir(root).filePath("NCBI"));
        QStringList installs = ncbi.entryList({"blast-*"}, QDir::Dirs);
        std::sort(installs.begin(), installs.end(), [](const QString &a, const QString &b)
        {
            return QVersionNumber::fromString(a.mid(6)) > QVersionNumber::fromString(b.mid(6));
        });
        for (const QString &install : installs)
            findMissing({ncbi.filePath(install + "/bin")});
    }
#elif defined(Q_OS_MACOS)
    findMissing({"/opt/local/bin", "/usr/local/bin", "/opt/homebrew/bin", "/usr/local/ncbi/blast/bin"});
#else
    findMissing({"/usr/local/bin", "/usr/bin"});
#endif
}

QString BlastPrograms::missingSearchTool(BlastQueries &queries) const
{
    if (blastn.isEmpty() && queries.getQueryCount(NUCLEOTIDE) > 0)
        return "blastn";
    if (tblastn.isEmpty() && queries.getQueryCount(PROTEIN) > 0)
        return "tblastn";
    return {};
}

//Only the worker touches its process. It handles cancellation messages itself.
QString BlastPrograms::run(QProcess &process, const QString &path, const QStringList &arguments,
                           const std::atomic<bool> &cancelled)
{
    if (cancelled)
        return {};

    process.start(path, arguments);
    while (!process.waitForFinished(50) && process.state() != QProcess::NotRunning)
    {
        if (cancelled)
            process.kill();
    }

    if (cancelled)
        return {};

    const QString program = QDir::toNativeSeparators(path);
    if (process.error() == QProcess::FailedToStart)
        return "Could not start " + program + ".\n" + process.errorString() +
               "\nCheck that the BLAST+ executable and its dependencies are installed and accessible.";

    if (process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0)
        return {};

    QString error = program + (process.exitStatus() == QProcess::CrashExit
                               ? QString(" crashed.")
                               : QString(" exited with code %1.").arg(process.exitCode()));
    const QString details = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
    if (!details.isEmpty())
        error += "\n\n" + details;
    return error;
}
