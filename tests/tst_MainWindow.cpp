#include "MainWindow.h"

#include <QAction>
#include <QDir>
#include <QFileInfo>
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
    void navigationHistoryIsIndependentPerTab();
    void newNavigationTruncatesForwardHistory();
    void navigationShortcutsAreRegistered();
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

QTEST_MAIN(MainWindowTest)
#include "tst_MainWindow.moc"
