#include "FileOperations.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace {
void setError(QString *target, const QString &message)
{
    if (target) *target = message;
}
}

bool FileOperations::createFile(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        setError(error, file.errorString());
        return false;
    }
    return true;
}

bool FileOperations::createDirectory(const QString &path, QString *error)
{
    const QFileInfo info(path);
    if (info.exists()) {
        setError(error, QStringLiteral("The destination already exists."));
        return false;
    }
    if (!QDir().mkpath(path)) {
        setError(error, QStringLiteral("The directory could not be created."));
        return false;
    }
    return true;
}

bool FileOperations::copyFile(const QString &source, const QString &destination, QString *error)
{
    const QFileInfo sourceInfo(source);
    if (!sourceInfo.isFile()) {
        setError(error, QStringLiteral("The source is not a regular file."));
        return false;
    }
    if (QFileInfo::exists(destination)) {
        setError(error, QStringLiteral("The destination already exists."));
        return false;
    }
    if (!QFile::copy(source, destination)) {
        setError(error, QStringLiteral("The file could not be copied."));
        return false;
    }
    return true;
}

bool FileOperations::movePath(const QString &source, const QString &destination, QString *error)
{
    const QFileInfo sourceInfo(source);
    if (!sourceInfo.exists()) {
        setError(error, QStringLiteral("The source does not exist."));
        return false;
    }
    if (QFileInfo::exists(destination)) {
        setError(error, QStringLiteral("The destination already exists."));
        return false;
    }
    if (!QDir().rename(source, destination)) {
        setError(error, QStringLiteral("The item could not be moved. Cross-volume moves are not supported yet."));
        return false;
    }
    return true;
}

bool FileOperations::removePath(const QString &path, QString *error)
{
    const QFileInfo info(path);
    if (!info.exists() && !info.isSymLink()) {
        setError(error, QStringLiteral("The item does not exist."));
        return false;
    }
    const bool removed = info.isDir() && !info.isSymLink()
        ? QDir(path).removeRecursively()
        : QFile::remove(path);
    if (!removed) setError(error, QStringLiteral("The item could not be removed."));
    return removed;
}
