#pragma once

#include <QMainWindow>
#include <QStringList>

class QCloseEvent;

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
    void navigate(const QString &path, bool recordHistory = true);
    void addTab(const QString &path);
    void showContextMenu(const QPoint &position);
    void calculateSelectedHash();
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
    QString m_currentPath;
    QStringList m_history;
    int m_historyIndex = -1;
};
