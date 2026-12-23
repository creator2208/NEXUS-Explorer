#pragma once

#include <QString>
#include <functional>

class FileOperations final
{
public:
    static bool createFile(const QString &path, QString *error = nullptr);
    static bool createDirectory(const QString &path, QString *error = nullptr);
    static bool copyPath(const QString &source, const QString &destination, QString *error = nullptr);
    using CopyProgress = std::function<bool(qint64 bytesCopied, qint64 totalBytes)>;
    static bool copyPathWithProgress(const QString &source, const QString &destination,
                                     const CopyProgress &progress, QString *error = nullptr);
    static bool copyFile(const QString &source, const QString &destination, QString *error = nullptr);
    static bool movePath(const QString &source, const QString &destination, QString *error = nullptr);\n    static bool movePathWithProgress(const QString &source, const QString &destination,\n                                     const CopyProgress &progress, QString *error = nullptr);
    static bool removePath(const QString &path, QString *error = nullptr);
};
