#include "FileOperations.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <functional>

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

namespace {
bool calculateTreeSize(const QFileInfo &root, qint64 &total, QString *error)
{
    if (root.isSymLink()) {
        setError(error, QStringLiteral("Symbolic links are not copied for safety."));
        return false;
    }
    if (root.isFile()) {
        total += root.size();
        return true;
    }
    if (!root.isDir()) {
        setError(error, QStringLiteral("The source contains an unsupported filesystem item."));
        return false;
    }
    QDirIterator it(root.absoluteFilePath(),
                    QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                    QDirIterator::NoIteratorFlags);
    while (it.hasNext()) {
        it.next();
        if (!calculateTreeSize(it.fileInfo(), total, error))
            return false;
    }
    return true;
}

bool copyFileStream(const QString &source, const QString &destination,
                    qint64 &copied, qint64 total,
                    const FileOperations::CopyProgress &progress, QString *error)
{
    QFile input(source);
    if (!input.open(QIODevice::ReadOnly)) {
        setError(error, input.errorString());
        return false;
    }
    QFile output(destination);
    if (!output.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        setError(error, output.errorString());
        return false;
    }

    constexpr qint64 chunkSize = 1024 * 1024;
    while (!input.atEnd()) {
        const QByteArray chunk = input.read(chunkSize);
        if (chunk.isEmpty() && input.error() != QFileDevice::NoError) {
            setError(error, input.errorString());
            output.close();
            QFile::remove(destination);
            return false;
        }
        if (!chunk.isEmpty() && output.write(chunk) != chunk.size()) {
            setError(error, output.errorString());
            output.close();
            QFile::remove(destination);
            return false;
        }
        copied += chunk.size();
        if (progress && !progress(copied, total)) {
            setError(error, QStringLiteral("Copy operation was cancelled."));
            output.close();
            QFile::remove(destination);
            return false;
        }
    }
    if (!output.flush()) {
        setError(error, output.errorString());
        output.close();
        QFile::remove(destination);
        return false;
    }
    return true;
}

bool copyTreeStreaming(const QString &source, const QString &destination,
                       qint64 &copied, qint64 total,
                       const FileOperations::CopyProgress &progress, QString *error)
{
    const QFileInfo info(source);
    if (info.isSymLink()) {
        setError(error, QStringLiteral("Symbolic links are not copied for safety."));
        return false;
    }
    if (info.isFile())
        return copyFileStream(source, destination, copied, total, progress, error);
    if (!info.isDir()) {
        setError(error, QStringLiteral("The source contains an unsupported filesystem item."));
        return false;
    }
    if (!QDir().mkdir(destination)) {
        setError(error, QStringLiteral("The destination directory could not be created."));
        return false;
    }
    QDir dir(source);
    const QFileInfoList entries = dir.entryInfoList(
        QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
    for (const QFileInfo &entry : entries) {
        if (!copyTreeStreaming(entry.absoluteFilePath(),
                               QDir(destination).filePath(entry.fileName()),
                               copied, total, progress, error)) {
            QDir(destination).removeRecursively();
            return false;
        }
    }
    return true;
}
}

bool FileOperations::copyPathWithProgress(const QString &source, const QString &destination,
                                          const CopyProgress &progress, QString *error)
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
#ifdef Q_OS_WIN
    const bool samePath = sourcePath.compare(destinationPath, Qt::CaseInsensitive) == 0;
#else
    const bool samePath = sourcePath == destinationPath;
#endif
    if (samePath || QFileInfo::exists(destinationPath)) {
        setError(error, QStringLiteral("The destination must be new and different from the source."));
        return false;
    }
    if (info.isDir()) {
        const QString prefix = sourcePath.endsWith(QDir::separator())
            ? sourcePath : sourcePath + QDir::separator();
#ifdef Q_OS_WIN
        const bool nested = destinationPath.startsWith(prefix, Qt::CaseInsensitive);
#else
        const bool nested = destinationPath.startsWith(prefix);
#endif
        if (nested) {
            setError(error, QStringLiteral("A directory cannot be copied into itself."));
            return false;
        }
    }

    qint64 total = 0;
    if (!calculateTreeSize(info, total, error))
        return false;
    qint64 copied = 0;
    if (progress && !progress(0, total)) {
        setError(error, QStringLiteral("Copy operation was cancelled."));
        return false;
    }
    if (!copyTreeStreaming(sourcePath, destinationPath, copied, total, progress, error)) {
        if (QFileInfo(destinationPath).isDir())
            QDir(destinationPath).removeRecursively();
        else
            QFile::remove(destinationPath);
        return false;
    }
    if (progress && !progress(total, total)) {
        if (QFileInfo(destinationPath).isDir())
            QDir(destinationPath).removeRecursively();
        else
            QFile::remove(destinationPath);
        setError(error, QStringLiteral("Copy operation was cancelled."));
        return false;
    }
    return true;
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

bool FileOperations::movePathWithProgress(const QString &source, const QString &destination,
                                                   const CopyProgress &progress, QString *error)
{
    if (error) error->clear();
    if (source.trimmed().isEmpty() || destination.trimmed().isEmpty()
        || isFilesystemRoot(source)) {
        setError(error, QStringLiteral("A valid non-root source and destination are required."));
        return false;
    }

    const QFileInfo sourceInfo(source);
    if (!sourceInfo.exists() || sourceInfo.isSymLink()) {
        setError(error, QStringLiteral("The source must exist and must not be a symbolic link."));
        return false;
    }
    if (QFileInfo::exists(destination)) {
        setError(error, QStringLiteral("The destination already exists."));
        return false;
    }

    const QString sourcePath = QDir::cleanPath(sourceInfo.absoluteFilePath());
    const QString destinationPath = QDir::cleanPath(QFileInfo(destination).absoluteFilePath());
#ifdef Q_OS_WIN
    const bool samePath = sourcePath.compare(destinationPath, Qt::CaseInsensitive) == 0;
#else
    const bool samePath = sourcePath == destinationPath;
#endif
    if (samePath) {
        setError(error, QStringLiteral("Source and destination must be different."));
        return false;
    }
    if (sourceInfo.isDir()) {
        const QString prefix = sourcePath.endsWith(QDir::separator())
            ? sourcePath : sourcePath + QDir::separator();
#ifdef Q_OS_WIN
        const bool nested = destinationPath.startsWith(prefix, Qt::CaseInsensitive);
#else
        const bool nested = destinationPath.startsWith(prefix);
#endif
        if (nested) {
            setError(error, QStringLiteral("A directory cannot be moved into itself."));
            return false;
        }
    }

    qint64 total = 0;
    if (!calculateTreeSize(sourceInfo, total, error))
        return false;
    if (progress && !progress(0, total)) {
        setError(error, QStringLiteral("Move operation was cancelled."));
        return false;
    }

    // Same-volume rename is atomic and avoids copying file data.
    if (QDir().rename(source, destination)) {
        if (progress)
            progress(total, total);
        return true;
    }

    // Cross-volume fallback: stream-copy first, then remove the source.
    QString copyError;
    if (!copyPathWithProgress(sourcePath, destinationPath, progress, &copyError)) {
        setError(error, QStringLiteral("Move failed during copy: ") + copyError);
        return false;
    }

    QString removeError;
    if (!removePath(sourcePath, &removeError)) {
        QString rollbackError;
        removePath(destinationPath, &rollbackError);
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
