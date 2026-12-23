#pragma once

#include <QMainWindow>
#include <QtGlobal>

class FileOperationQueue;
class QTableWidget;

class QCloseEvent;
class QThread;
class CopyWorker;
class HashWorker;
class MoveWorker;

class QFileSystemModel;
class QLineEdit;
class QTabWidget;
class QTreeView;
class QTableView;
class QLabel;

class MainWindow final : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void createUi();
    void createDeveloperDock();
    void createOperationsDock();
    void refreshOperationsTable();
    void startNextQueuedOperation();
    void navigate(const QString &path, bool recordHistory = true);
    void addTab(const QString &path);
    void showContextMenu(const QPoint &position);
    void calculateSelectedHash();
    void startAsyncHash(const QString &filePath, quint64 existingTaskId = 0);
    void startAsyncMove(const QString &source, const QString &destination, quint64 existingTaskId = 0);
    void startAsyncCopy(const QString &source, const QString &destination, quint64 existingTaskId = 0);
    void launchTerminal();
    void runGitStatus();
    void setDarkTheme(bool enabled);

protected:
    void closeEvent(QCloseEvent *event) override;

    QFileSystemModel *m_fileModel = nullptr;
    QTreeView *m_sidebar = nullptr;
    QTabWidget *m_tabs = nullptr;
    QLineEdit *m_address = nullptr;
    QLineEdit *m_search = nullptr;
    QLabel *m_status = nullptr;
    FileOperationQueue *m_operationQueue = nullptr;
    QTableWidget *m_operationsTable = nullptr;
    quint64 m_copyTaskId = 0;
    quint64 m_moveTaskId = 0;
    quint64 m_hashTaskId = 0;
    QString m_currentPath;
    QThread *m_copyThread = nullptr;
    CopyWorker *m_copyWorker = nullptr;
    QThread *m_hashThread = nullptr;
    HashWorker *m_hashWorker = nullptr;
    QThread *m_moveThread = nullptr;
    MoveWorker *m_moveWorker = nullptr;
};
