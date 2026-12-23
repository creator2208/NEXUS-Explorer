#include "FileOperations.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

namespace {
void setError(QString *target, const QString &message)
{
    if (target) *target = message;
}

bool isFilesystemRoot(const QString &path)
{
    const QString absolute = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
    const QString root = QDir::cleanPath(QDir(absolute).rootPath());
#ifdef Q_OS_WIN
    return absolute.compare(root, Qt::CaseInsensitive) == 0;
#else
    return absolute == root;
#endif
}

bool copyDirectoryTree(const QString &source, const QString &destination, QString *error)
{
    QDir sourceDir(source);
    if (!sourceDir.exists()) {
        setError(error, QStringLiteral("The source directory does not exist."));
        return false;
    }
    if (QFileInfo::exists(destination)) {
        setError(error, QStringLiteral("The destination already exists."));
        return false;
    }
    if (!QDir().mkpath(destination)) {
        setError(error, QStringLiteral("The destination directory could not be created."));
        return false;
    }

    const QFileInfoList entries = sourceDir.entryInfoList(
        QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
    for (const QFileInfo &entry : entries) {
        const QString target = QDir(destination).filePath(entry.fileName());
        if (entry.isSymLink()) {
            setError(error, QStringLiteral("Symbolic links are not copied for safety."));
            QDir(destination).removeRecursively();
            return false;
        }
        const bool ok = entry.isDir()
            ? copyDirectoryTree(entry.absoluteFilePath(), target, error)
            : QFile::copy(entry.absoluteFilePath(), target);
        if (!ok) {
            if (error && error->isEmpty())
                setError(error, QStringLiteral("An item in the directory could not be copied."));
            QDir(destination).removeRecursively();
            return false;
        }
    }
    return true;
}
}

bool FileOperations::createFile(const QString &path, QString *error)
{
    if (error) error->clear();
    if (path.trimmed().isEmpty() || isFilesystemRoot(path)) {
        setError(error, QStringLiteral("A valid non-root file path is required."));
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        setError(error, file.errorString());
        return false;
    }
    return true;
}

bool FileOperations::createDirectory(const QString &path, QString *error)
{
    if (error) error->clear();
    if (path.trimmed().isEmpty() || isFilesystemRoot(path)) {
        setError(error, QStringLiteral("A valid non-root directory path is required."));
        return false;
    }
    if (QFileInfo::exists(path)) {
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
    if (error) error->clear();
    if (source.trimmed().isEmpty() || destination.trimmed().isEmpty()) {
        setError(error, QStringLiteral("Source and destination paths are required."));
        return false;
    }
    const QFileInfo sourceInfo(source);
    if (!sourceInfo.isFile() || sourceInfo.isSymLink()) {
        setError(error, QStringLiteral("The source must be a regular file, not a symbolic link."));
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

bool FileOperations::copyPath(const QString &source, const QString &destination, QString *error)
{
    if (error) error->clear();
    if (source.trimmed().isEmpty() || destination.trimmed().isEmpty()
        || isFilesystemRoot(source)) {
        setError(error, QStringLiteral("A valid non-root source and destination are required."));
        return false;
    }
    const QFileInfo info(source);
    if (!info.exists() || info.isSymLink()) {
        setError(error, QStringLiteral("The source does not exist or is a symbolic link."));
        return false;
    }
    const QString sourcePath = QDir::cleanPath(info.absoluteFilePath());
    const QString destinationPath = QDir::cleanPath(QFileInfo(destination).absoluteFilePath());
    if (sourcePath == destinationPath) {
        setError(error, QStringLiteral("Source and destination must be different."));
        return false;
    }
    if (info.isDir()) {
        const QString prefix = sourcePath.endsWith(QDir::separator())
            ? sourcePath : sourcePath + QDir::separator();
        if (destinationPath.startsWith(prefix, Qt::CaseInsensitive)) {
            setError(error, QStringLiteral("A directory cannot be copied into itself."));
            return false;
        }
        return copyDirectoryTree(source, destination, error);
    }
    return copyFile(source, destination, error);
}

bool FileOperations::movePath(const QString &source, const QString &destination, QString *error)
{
    if (error) error->clear();
    if (source.trimmed().isEmpty() || destination.trimmed().isEmpty()
        || isFilesystemRoot(source)) {
        setError(error, QStringLiteral("A valid non-root source and destination are required."));
        return false;
    }
    const QFileInfo sourceInfo(source);
    if (!sourceInfo.exists() && !sourceInfo.isSymLink()) {
        setError(error, QStringLiteral("The source does not exist."));
        return false;
    }
    if (QFileInfo::exists(destination)) {
        setError(error, QStringLiteral("The destination already exists."));
        return false;
    }
    if (sourceInfo.isDir()) {
        const QString sourcePath = QDir::cleanPath(sourceInfo.absoluteFilePath());
        const QString destinationPath = QDir::cleanPath(QFileInfo(destination).absoluteFilePath());
        const QString prefix = sourcePath.endsWith(QDir::separator())
            ? sourcePath : sourcePath + QDir::separator();
        if (destinationPath.startsWith(prefix, Qt::CaseInsensitive)) {
            setError(error, QStringLiteral("A directory cannot be moved into itself."));
            return false;
        }
    }
    if (QDir().rename(source, destination))
        return true;

    // Cross-volume fallback: copy first, then remove the source only after a complete copy.
    QString copyError;
    if (!copyPath(source, destination, &copyError)) {
        setError(error, QStringLiteral("Move failed during copy: ") + copyError);
        return false;
    }
    QString removeError;
    if (!removePath(source, &removeError)) {
        QString rollbackError;
        removePath(destination, &rollbackError);
        setError(error, QStringLiteral("Move copied the item but could not remove the source: ") + removeError);
        return false;
    }
    return true;
}

bool FileOperations::removePath(const QString &path, QString *error)
{
    if (error) error->clear();
    if (path.trimmed().isEmpty() || isFilesystemRoot(path)) {
        setError(error, QStringLiteral("Refusing to remove an empty path or filesystem root."));
        return false;
    }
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
