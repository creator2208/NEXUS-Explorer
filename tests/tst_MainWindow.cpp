#include "MainWindow.h"

#include <QDir>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableView>
#include <QTemporaryDir>
#include <QFileSystemModel>
#include <QtTest>

class MainWindowTest final : public QObject
{
    Q_OBJECT
private slots:
    void tabsKeepIndependentDirectories();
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

QTEST_MAIN(MainWindowTest)
#include "tst_MainWindow.moc"
