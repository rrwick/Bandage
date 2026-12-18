#ifndef TEXTFILE_H
#define TEXTFILE_H

#include <QSaveFile>
#include <QTextStream>
#include <functional>

// A short write can set only the stream error, even when commit() would succeed.
inline bool flushTextFile(QTextStream &out, QFileDevice &file)
{
    out.flush();
    return out.status() == QTextStream::Ok && file.error() == QFileDevice::NoError && file.flush();
}

inline QString textSaveError(const QString &filename, const QFileDevice &file)
{
    QString reason = file.errorString();
    if (file.error() == QFileDevice::NoError || reason == "Unknown error")
        reason = "Incomplete write. Check the available disk space.";
    return "Could not save " + filename + ": " + reason;
}

// Return an empty string on success. On failure QSaveFile discards its temporary file.
inline QString saveTextFile(const QString &filename, const std::function<void(QTextStream &)> &write)
{
    QSaveFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return textSaveError(filename, file);

    QTextStream out(&file);
    write(out);
    if (!flushTextFile(out, file) || !file.commit())
        return textSaveError(filename, file);
    return {};
}

#endif // TEXTFILE_H
