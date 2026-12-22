#include "FileOperations.h"

#include <QFile>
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

QTEST_GUILESS_MAIN(FileOperationsTest)
#include "tst_FileOperations.moc"
