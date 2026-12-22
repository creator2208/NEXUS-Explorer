#include "FileOperations.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

class FileOperationsTest final : public QObject
{
    Q_OBJECT
private slots:
    void createsFile();
    void createsDirectory();
    void copiesFileWithoutOverwrite();
    void movesFile();
    void removesFile();
    void copiesDirectoryTree();
    void rejectsSymbolicLinkCopy();
    void rejectsCopyIntoSource();
    void rejectsMoveIntoSource();
};

void FileOperationsTest::createsFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QString error;
    const QString path = dir.filePath("sample.txt");
    QVERIFY2(FileOperations::createFile(path, &error), qPrintable(error));
    QVERIFY(QFileInfo::exists(path));
    QVERIFY(!FileOperations::createFile(path, &error));
}

void FileOperationsTest::createsDirectory()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QString error;
    const QString path = dir.filePath("nested/folder");
    QVERIFY2(FileOperations::createDirectory(path, &error), qPrintable(error));
    QVERIFY(QFileInfo(path).isDir());
}

void FileOperationsTest::copiesFileWithoutOverwrite()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath("source.txt");
    const QString destination = dir.filePath("copy.txt");
    QFile file(source);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write("nexus"), qint64(5));
    file.close();
    QString error;
    QVERIFY2(FileOperations::copyFile(source, destination, &error), qPrintable(error));
    QVERIFY(!FileOperations::copyFile(source, destination, &error));
    QFile copied(destination);
    QVERIFY(copied.open(QIODevice::ReadOnly));
    QCOMPARE(copied.readAll(), QByteArray("nexus"));
}

void FileOperationsTest::movesFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath("before.txt");
    const QString destination = dir.filePath("after.txt");
    QFile file(source);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();
    QString error;
    QVERIFY2(FileOperations::movePath(source, destination, &error), qPrintable(error));
    QVERIFY(!QFileInfo::exists(source));
    QVERIFY(QFileInfo::exists(destination));
}

void FileOperationsTest::removesFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath("remove.txt");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();
    QString error;
    QVERIFY2(FileOperations::removePath(path, &error), qPrintable(error));
    QVERIFY(!QFileInfo::exists(path));
}

void FileOperationsTest::copiesDirectoryTree()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath("source");
    const QString nested = QDir(source).filePath("nested");
    QVERIFY(QDir().mkpath(nested));
    QFile file(QDir(nested).filePath("data.txt"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write("tree"), qint64(4));
    file.close();

    QString error;
    const QString destination = dir.filePath("destination");
    QVERIFY2(FileOperations::copyPath(source, destination, &error), qPrintable(error));
    QFile copied(QDir(destination).filePath("nested/data.txt"));
    QVERIFY(copied.open(QIODevice::ReadOnly));
    QCOMPARE(copied.readAll(), QByteArray("tree"));
}

void FileOperationsTest::rejectsSymbolicLinkCopy()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString target = dir.filePath("target.txt");
    QFile file(target);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();
    const QString link = dir.filePath("link.txt");
    if (!QFile::link(target, link))
        QSKIP("Symbolic links are unavailable on this platform or account.");
    QString error;
    QVERIFY(!FileOperations::copyPath(link, dir.filePath("copy.txt"), &error));
}

void FileOperationsTest::rejectsCopyIntoSource()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath("folder");
    QVERIFY(QDir().mkpath(source));
    QString error;
    QVERIFY(!FileOperations::copyPath(source, QDir(source).filePath("child"), &error));
}

void FileOperationsTest::rejectsMoveIntoSource()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath("folder");
    QVERIFY(QDir().mkpath(source));
    QString error;
    QVERIFY(!FileOperations::movePath(source, QDir(source).filePath("child"), &error));
}

QTEST_GUILESS_MAIN(FileOperationsTest)
#include "tst_FileOperations.moc"
