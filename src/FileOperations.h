#pragma once

#include <QString>

class FileOperations final
{
public:
    static bool createFile(const QString &path, QString *error = nullptr);
    static bool createDirectory(const QString &path, QString *error = nullptr);
    static bool copyPath(const QString &source, const QString &destination, QString *error = nullptr);
    static bool copyFile(const QString &source, const QString &destination, QString *error = nullptr);
    static bool movePath(const QString &source, const QString &destination, QString *error = nullptr);
    static bool removePath(const QString &path, QString *error = nullptr);
};
