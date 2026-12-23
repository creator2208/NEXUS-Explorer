#include "MainWindow.h"
#include "CopyWorker.h"
#include "HashWorker.h"
#include "MoveWorker.h"
#include "FileOperationQueue.h"

#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableView>
#include <QTableWidget>
#include <QDockWidget>
#include <QTemporaryDir>
#include <QFileSystemModel>
#include <QtTest>

class MainWindowTest final : public QObject
{
    Q_OBJECT
private slots:
    void tabsKeepIndependentDirectories();
    void navigationHistoryIsIndependentPerTab();
    void newNavigationTruncatesForwardHistory();
    void navigationShortcutsAreRegistered();
    void copyWorkerCompletesAndReportsProgress();
    void copyWorkerHonorsPreRunCancellation();
    void hashWorkerReturnsSha256AndProgress();
    void hashWorkerHonorsCancellation();
    void moveWorkerMovesFileAndReportsProgress();
    void moveWorkerHonorsCancellation();
    void operationQueueRunsTasksSequentially();
    void operationQueueCancelsQueuedTasks();
    void operationQueueRetriesFailedTasks();
    void operationQueueClearsFinishedHistory();
    void operationsDockIsAvailable();
};

void MainWindowTest::tabsKeepIndependentDirectories()
{
    QTemporaryDir first;
    QTemporaryDir second;
    QVERIFY(first.isValid());
    QVERIFY(second.isValid());

    MainWindow window;
    auto *tabs = window.findChild<QTabWidget *>("directoryTabs");
    auto *address = window.findChild<QLineEdit *>("addressBar");
    auto *newTab = window.findChild<QPushButton *>("newTabButton");
    QVERIFY(tabs);
    QVERIFY(address);
    QVERIFY(newTab);
    QCOMPARE(tabs->count(), 1);

    address->setText(first.path());
    QVERIFY(QMetaObject::invokeMethod(address, "returnPressed", Qt::DirectConnection));
    auto *firstView = qobject_cast<QTableView *>(tabs->widget(0));
    QVERIFY(firstView);
    auto *model = qobject_cast<QFileSystemModel *>(firstView->model());
    QVERIFY(model);
    QCOMPARE(QDir::cleanPath(model->filePath(firstView->rootIndex())),
             QDir::cleanPath(first.path()));

    newTab->click();
    QCOMPARE(tabs->count(), 2);
    address->setText(second.path());
    QVERIFY(QMetaObject::invokeMethod(address, "returnPressed", Qt::DirectConnection));
    auto *secondView = qobject_cast<QTableView *>(tabs->widget(1));
    QVERIFY(secondView);
    QCOMPARE(QDir::cleanPath(model->filePath(secondView->rootIndex())),
             QDir::cleanPath(second.path()));

    tabs->setCurrentIndex(0);
    QCOMPARE(QDir::cleanPath(address->text()), QDir::cleanPath(first.path()));
    QCOMPARE(QDir::cleanPath(model->filePath(firstView->rootIndex())),
             QDir::cleanPath(first.path()));
}

void MainWindowTest::navigationHistoryIsIndependentPerTab()
{
    QTemporaryDir root;
    QVERIFY(root.isValid());
    const QString first = root.filePath("first");
    const QString firstChild = QDir(first).filePath("child");
    const QString second = root.filePath("second");
    QVERIFY(QDir().mkpath(firstChild));
    QVERIFY(QDir().mkpath(second));

    MainWindow window;
    auto *tabs = window.findChild<QTabWidget *>("directoryTabs");
    auto *address = window.findChild<QLineEdit *>("addressBar");
    auto *back = window.findChild<QPushButton *>("backButton");
    auto *forward = window.findChild<QPushButton *>("forwardButton");
    auto *newTab = window.findChild<QPushButton *>("newTabButton");
    QVERIFY(tabs && address && back && forward && newTab);

    address->setText(first);
    QVERIFY(QMetaObject::invokeMethod(address, "returnPressed", Qt::DirectConnection));
    address->setText(firstChild);
    QVERIFY(QMetaObject::invokeMethod(address, "returnPressed", Qt::DirectConnection));
    QCOMPARE(QDir::cleanPath(address->text()), QDir::cleanPath(firstChild));

    newTab->click();
    address->setText(second);
    QVERIFY(QMetaObject::invokeMethod(address, "returnPressed", Qt::DirectConnection));
    QCOMPARE(QDir::cleanPath(address->text()), QDir::cleanPath(second));

    back->click();
    QCOMPARE(QDir::cleanPath(address->text()), QDir::cleanPath(firstChild));
    tabs->setCurrentIndex(0);
    QCOMPARE(QDir::cleanPath(address->text()), QDir::cleanPath(firstChild));
    back->click();
    QCOMPARE(QDir::cleanPath(address->text()), QDir::cleanPath(first));
    forward->click();
    QCOMPARE(QDir::cleanPath(address->text()), QDir::cleanPath(firstChild));
}


void MainWindowTest::newNavigationTruncatesForwardHistory()
{
    QTemporaryDir root;
    QVERIFY(root.isValid());
    const QString a = root.filePath("a");
    const QString b = root.filePath("b");
    const QString c = root.filePath("c");
    QVERIFY(QDir().mkpath(a));
    QVERIFY(QDir().mkpath(b));
    QVERIFY(QDir().mkpath(c));

    MainWindow window;
    auto *address = window.findChild<QLineEdit *>("addressBar");
    auto *back = window.findChild<QPushButton *>("backButton");
    auto *forward = window.findChild<QPushButton *>("forwardButton");
    QVERIFY(address && back && forward);

    address->setText(a);
    QVERIFY(QMetaObject::invokeMethod(address, "returnPressed", Qt::DirectConnection));
    address->setText(b);
    QVERIFY(QMetaObject::invokeMethod(address, "returnPressed", Qt::DirectConnection));
    back->click();
    QCOMPARE(QDir::cleanPath(address->text()), QDir::cleanPath(a));

    address->setText(c);
    QVERIFY(QMetaObject::invokeMethod(address, "returnPressed", Qt::DirectConnection));
    forward->click();
    QCOMPARE(QDir::cleanPath(address->text()), QDir::cleanPath(c));
}

void MainWindowTest::navigationShortcutsAreRegistered()
{
    MainWindow window;
    const QStringList names = {
        "navigateBackAction", "navigateForwardAction", "navigateUpAction",
        "focusAddressAction", "focusSearchAction"
    };
    for (const QString &name : names)
        QVERIFY2(window.findChild<QAction *>(name), qPrintable(name));
}

void MainWindowTest::copyWorkerCompletesAndReportsProgress()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath("worker-source.bin");
    QFile file(source);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(QByteArray(2 * 1024 * 1024, 75)), qint64(2 * 1024 * 1024));
    file.close();

    CopyWorker worker(source, dir.filePath("worker-copy.bin"));
    QSignalSpy progressSpy(&worker, &CopyWorker::progressChanged);
    QSignalSpy finishedSpy(&worker, &CopyWorker::finished);
    QVERIFY(progressSpy.isValid());
    QVERIFY(finishedSpy.isValid());
    worker.run();

    QCOMPARE(finishedSpy.size(), 1);
    const QList<QVariant> result = finishedSpy.takeFirst();
    QVERIFY(result.at(0).toBool());
    QVERIFY(progressSpy.size() >= 2);
    QVERIFY(QFileInfo::exists(dir.filePath("worker-copy.bin")));
}

void MainWindowTest::copyWorkerHonorsPreRunCancellation()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath("cancel-source.bin");
    QFile file(source);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(QByteArray(1024, 65)), qint64(1024));
    file.close();

    CopyWorker worker(source, dir.filePath("cancel-copy.bin"));
    QSignalSpy finishedSpy(&worker, &CopyWorker::finished);
    worker.cancel();
    worker.run();

    QCOMPARE(finishedSpy.size(), 1);
    const QList<QVariant> result = finishedSpy.takeFirst();
    QVERIFY(!result.at(0).toBool());
    QVERIFY(result.at(1).toString().contains("cancelled", Qt::CaseInsensitive));
    QVERIFY(!QFileInfo::exists(dir.filePath("cancel-copy.bin")));
}

void MainWindowTest::hashWorkerReturnsSha256AndProgress()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath("hash-source.bin");
    QFile file(source);
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray payload("NEXUS Explorer background hashing");
    QCOMPARE(file.write(payload), qint64(payload.size()));
    file.close();

    HashWorker worker(source);
    QSignalSpy progressSpy(&worker, &HashWorker::progressChanged);
    QSignalSpy finishedSpy(&worker, &HashWorker::finished);
    QVERIFY(progressSpy.isValid());
    QVERIFY(finishedSpy.isValid());
    worker.run();

    QCOMPARE(finishedSpy.size(), 1);
    const QList<QVariant> result = finishedSpy.takeFirst();
    QVERIFY(result.at(0).toBool());
    QCOMPARE(result.at(1).toString(),
             QString::fromLatin1(QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex()));
    QVERIFY(progressSpy.size() >= 2);
}

void MainWindowTest::hashWorkerHonorsCancellation()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath("hash-cancel-source.bin");
    QFile file(source);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(QByteArray(1024, 90)), qint64(1024));
    file.close();

    HashWorker worker(source);
    QSignalSpy finishedSpy(&worker, &HashWorker::finished);
    worker.cancel();
    worker.run();

    QCOMPARE(finishedSpy.size(), 1);
    const QList<QVariant> result = finishedSpy.takeFirst();
    QVERIFY(!result.at(0).toBool());
    QVERIFY(result.at(2).toString().contains("cancelled", Qt::CaseInsensitive));
}

void MainWindowTest::moveWorkerMovesFileAndReportsProgress()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath("move-source.bin");
    QFile file(source);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(QByteArray(1024 * 1024, 77)), qint64(1024 * 1024));
    file.close();

    const QString destination = dir.filePath("move-destination.bin");
    MoveWorker worker(source, destination);
    QSignalSpy progressSpy(&worker, &MoveWorker::progressChanged);
    QSignalSpy finishedSpy(&worker, &MoveWorker::finished);
    worker.run();

    QCOMPARE(finishedSpy.size(), 1);
    const QList<QVariant> result = finishedSpy.takeFirst();
    QVERIFY(result.at(0).toBool());
    QVERIFY(progressSpy.size() >= 2);
    QVERIFY(!QFileInfo::exists(source));
    QVERIFY(QFileInfo::exists(destination));
}

void MainWindowTest::moveWorkerHonorsCancellation()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString source = dir.filePath("move-cancel-source.bin");
    QFile file(source);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(QByteArray(2048, 88)), qint64(2048));
    file.close();

    MoveWorker worker(source, dir.filePath("move-cancel-destination.bin"));
    QSignalSpy finishedSpy(&worker, &MoveWorker::finished);
    worker.cancel();
    worker.run();

    QCOMPARE(finishedSpy.size(), 1);
    const QList<QVariant> result = finishedSpy.takeFirst();
    QVERIFY(!result.at(0).toBool());
    QVERIFY(result.at(1).toString().contains("cancelled", Qt::CaseInsensitive));
    QVERIFY(QFileInfo::exists(source));
    QVERIFY(!QFileInfo::exists(dir.filePath("move-cancel-destination.bin")));
}

void MainWindowTest::operationQueueRetriesFailedTasks()
{
    FileOperationQueue queue;
    const quint64 id = queue.enqueue(FileOperationQueue::Type::Copy, "source", "destination");
    QVERIFY(queue.startNext());
    QVERIFY(queue.finish(id, false, "simulated failure"));
    QVERIFY(queue.retry(id));
    QCOMPARE(queue.task(id).state, FileOperationQueue::State::Queued);
    QVERIFY(queue.startNext());
    QVERIFY(queue.finish(id, true));
    QCOMPARE(queue.task(id).state, FileOperationQueue::State::Completed);
}

void MainWindowTest::operationQueueClearsFinishedHistory()
{
    FileOperationQueue queue;
    const quint64 completed = queue.enqueue(FileOperationQueue::Type::Hash, "file");
    QVERIFY(queue.startNext());
    QVERIFY(queue.finish(completed, true));
    const quint64 queued = queue.enqueue(FileOperationQueue::Type::Copy, "source", "target");
    QVERIFY(queue.cancel(queued));
    QCOMPARE(queue.clearFinished(), 2);
    QVERIFY(queue.tasks().isEmpty());
}

void MainWindowTest::operationsDockIsAvailable()
{
    MainWindow window;
    auto *dock = window.findChild<QDockWidget *>("fileOperationsDock");
    auto *table = window.findChild<QTableWidget *>("fileOperationsTable");
    auto *cancel = window.findChild<QPushButton *>("cancelOperationButton");
    auto *retry = window.findChild<QPushButton *>("retryOperationButton");
    auto *clear = window.findChild<QPushButton *>("clearFinishedOperationsButton");
    QVERIFY(dock);
    QVERIFY(table);
    QVERIFY(cancel);
    QVERIFY(retry);
    QVERIFY(clear);
    QCOMPARE(table->columnCount(), 4);
    QCOMPARE(table->horizontalHeaderItem(0)->text(), QString("Operation"));
    QCOMPARE(table->horizontalHeaderItem(2)->text(), QString("Status"));
}

QTEST_MAIN(MainWindowTest)
#include "tst_MainWindow.moc"
