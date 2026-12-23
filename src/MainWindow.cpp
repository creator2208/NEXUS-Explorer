#include "MainWindow.h"
#include "FileOperations.h"
#include "CopyWorker.h"
#include "HashWorker.h"
#include "MoveWorker.h"
#include "FileOperationQueue.h"

#include <QAction>
#include <functional>
#include <utility>
#include <QCloseEvent>
#include <QSettings>
#include <QApplication>
#include <QClipboard>
#include <QCryptographicHash>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QProgressDialog>
#include <QThread>
#include <QTimer>
#include <QPushButton>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableView>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QAbstractItemView>
#include <QToolBar>
#include <QTreeView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QDesktopServices>
#include <QUrl>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("NEXUS Explorer");
    resize(1440, 900);
    QSettings settings;
    if (settings.contains("window/geometry"))
        restoreGeometry(settings.value("window/geometry").toByteArray());
    m_fileModel = new QFileSystemModel(this);
    m_fileModel->setRootPath(QDir::rootPath());
    createUi();
    createDeveloperDock();
    createOperationsDock();
    const QString savedDirectory = settings.value("navigation/lastDirectory").toString();
    const QString startupDirectory = QFileInfo(savedDirectory).isDir()
        ? savedDirectory : QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    navigate(startupDirectory);
    setDarkTheme(settings.value("appearance/darkTheme", true).toBool());
}


void MainWindow::createOperationsDock()
{
    m_operationQueue = new FileOperationQueue(this);
    auto *dockWidget = new QDockWidget("File Operations", this);
    dockWidget->setObjectName("fileOperationsDock");
    m_operationsTable = new QTableWidget(dockWidget);
    m_operationsTable->setObjectName("fileOperationsTable");
    m_operationsTable->setColumnCount(4);
    m_operationsTable->setHorizontalHeaderLabels({"Operation", "Source", "Status", "Progress"});
    m_operationsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_operationsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_operationsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_operationsTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_operationsTable->verticalHeader()->setVisible(false);
    m_operationsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_operationsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    auto *panel = new QWidget(dockWidget);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->addWidget(m_operationsTable);
    auto *controls = new QHBoxLayout;
    auto *cancelButton = new QPushButton("Cancel selected", panel);
    cancelButton->setObjectName("cancelOperationButton");
    auto *retryButton = new QPushButton("Retry selected", panel);
    retryButton->setObjectName("retryOperationButton");
    auto *clearButton = new QPushButton("Clear finished", panel);
    clearButton->setObjectName("clearFinishedOperationsButton");
    controls->addWidget(cancelButton);
    controls->addWidget(retryButton);
    controls->addWidget(clearButton);
    controls->addStretch();
    layout->addLayout(controls);
    dockWidget->setWidget(panel);
    connect(cancelButton, &QPushButton::clicked, this, [this] {
        const int row = m_operationsTable->currentRow();
        if (row < 0 || !m_operationsTable->item(row, 0))
            return;
        const quint64 id = m_operationsTable->item(row, 0)->data(Qt::UserRole).toULongLong();
        if (id == m_operationQueue->activeTaskId()) {
            if (m_copyTaskId == id && m_copyWorker) m_copyWorker->cancel();
            else if (m_moveTaskId == id && m_moveWorker) m_moveWorker->cancel();
            else if (m_hashTaskId == id && m_hashWorker) m_hashWorker->cancel();
        } else if (!m_operationQueue->cancel(id)) {
            QMessageBox::information(this, "File Operations",
                "Only queued or currently running operations can be cancelled.");
        }
    });
    connect(retryButton, &QPushButton::clicked, this, [this] {
        const int row = m_operationsTable->currentRow();
        if (row < 0 || !m_operationsTable->item(row, 0))
            return;
        const quint64 id = m_operationsTable->item(row, 0)->data(Qt::UserRole).toULongLong();
        const auto task = m_operationQueue->task(id);
        if (task.state != FileOperationQueue::State::Failed
            && task.state != FileOperationQueue::State::Cancelled) {
            QMessageBox::information(this, "File Operations",
                "Select a failed or cancelled operation to retry.");
            return;
        }
        if (m_operationQueue->activeTaskId() != 0) {
            QMessageBox::information(this, "File Operations",
                "Wait for the active operation to finish before retrying.");
            return;
        }
        if (!m_operationQueue->retry(id))
            return;
        switch (task.type) {
        case FileOperationQueue::Type::Copy:
            startAsyncCopy(task.source, task.destination, id);
            break;
        case FileOperationQueue::Type::Move:
            startAsyncMove(task.source, task.destination, id);
            break;
        case FileOperationQueue::Type::Hash:
            startAsyncHash(task.source, id);
            break;
        case FileOperationQueue::Type::Delete:
            QMessageBox::information(this, "File Operations",
                "Retry for delete operations is not available yet.");
            m_operationQueue->cancel(id);
            break;
        }
    });
    connect(clearButton, &QPushButton::clicked, this, [this] {
        m_operationQueue->clearFinished();
    });
    addDockWidget(Qt::BottomDockWidgetArea, dockWidget);
    connect(m_operationQueue, &FileOperationQueue::queueChanged,
            this, &MainWindow::refreshOperationsTable);
    refreshOperationsTable();
}

void MainWindow::refreshOperationsTable()
{
    if (!m_operationQueue || !m_operationsTable)
        return;
    const auto tasks = m_operationQueue->tasks();
    m_operationsTable->setRowCount(tasks.size());
    const auto typeText = [](FileOperationQueue::Type type) {
        switch (type) {
        case FileOperationQueue::Type::Copy: return QStringLiteral("Copy");
        case FileOperationQueue::Type::Move: return QStringLiteral("Move");
        case FileOperationQueue::Type::Hash: return QStringLiteral("SHA-256");
        case FileOperationQueue::Type::Delete: return QStringLiteral("Delete");
        }
        return QStringLiteral("Unknown");
    };
    const auto stateText = [](FileOperationQueue::State state) {
        switch (state) {
        case FileOperationQueue::State::Queued: return QStringLiteral("Queued");
        case FileOperationQueue::State::Running: return QStringLiteral("Running");
        case FileOperationQueue::State::Completed: return QStringLiteral("Completed");
        case FileOperationQueue::State::Failed: return QStringLiteral("Failed");
        case FileOperationQueue::State::Cancelled: return QStringLiteral("Cancelled");
        }
        return QStringLiteral("Unknown");
    };
    for (int row = 0; row < tasks.size(); ++row) {
        const auto &task = tasks.at(row);
        const QString progress = task.totalBytes > 0
            ? QString("%1 / %2 bytes").arg(task.processedBytes).arg(task.totalBytes)
            : (task.state == FileOperationQueue::State::Running
                   ? QStringLiteral("Working...") : QStringLiteral("—"));
        auto *operationItem = new QTableWidgetItem(typeText(task.type));
        operationItem->setData(Qt::UserRole, QVariant::fromValue<qulonglong>(task.id));
        m_operationsTable->setItem(row, 0, operationItem);
        m_operationsTable->setItem(row, 1, new QTableWidgetItem(task.source));
        m_operationsTable->setItem(row, 2, new QTableWidgetItem(stateText(task.state)));
        m_operationsTable->setItem(row, 3, new QTableWidgetItem(progress));
        if (!task.error.isEmpty())
            m_operationsTable->item(row, 2)->setToolTip(task.error);
    }
}

void MainWindow::createUi()
{
    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(10, 10, 10, 8);
    layout->setSpacing(8);

    auto *top = new QHBoxLayout;
    auto *back = new QPushButton("←", central);
    back->setObjectName("backButton");
    auto *forward = new QPushButton("→", central);
    forward->setObjectName("forwardButton");
    auto *up = new QPushButton("↑", central);
    m_address = new QLineEdit(central);
    m_address->setObjectName("addressBar");
    m_address->setPlaceholderText("Enter a path");
    m_search = new QLineEdit(central);
    m_search->setPlaceholderText("Search this folder");
    auto *newTab = new QPushButton("+", central);
    newTab->setObjectName("newTabButton");
    top->addWidget(back); top->addWidget(forward); top->addWidget(up);
    top->addWidget(m_address, 4); top->addWidget(m_search, 2); top->addWidget(newTab);
    layout->addLayout(top);

    back->setToolTip("Back (Alt+Left)");
    forward->setToolTip("Forward (Alt+Right)");
    up->setObjectName("upButton");
    up->setToolTip("Up one folder (Alt+Up)");
    m_search->setObjectName("searchBar");

    auto addNavigationShortcut = [this](const QString &name, const QKeySequence &sequence,
                                        const QString &objectName, std::function<void()> callback) {
        auto *action = new QAction(name, this);
        action->setObjectName(objectName);
        action->setShortcut(sequence);
        action->setShortcutContext(Qt::WindowShortcut);
        addAction(action);
        connect(action, &QAction::triggered, this, std::move(callback));
    };
    addNavigationShortcut("Navigate back", QKeySequence(Qt::ALT | Qt::Key_Left),
                          "navigateBackAction", [back] { back->click(); });
    addNavigationShortcut("Navigate forward", QKeySequence(Qt::ALT | Qt::Key_Right),
                          "navigateForwardAction", [forward] { forward->click(); });
    addNavigationShortcut("Navigate up", QKeySequence(Qt::ALT | Qt::Key_Up),
                          "navigateUpAction", [up] { up->click(); });
    addNavigationShortcut("Focus address bar", QKeySequence(Qt::CTRL | Qt::Key_L),
                          "focusAddressAction", [this] { m_address->setFocus(); m_address->selectAll(); });
    addNavigationShortcut("Focus search", QKeySequence(Qt::CTRL | Qt::Key_F),
                          "focusSearchAction", [this] { m_search->setFocus(); m_search->selectAll(); });

    auto *toolbar = new QToolBar("Explorer commands", central);
    toolbar->setMovable(false);
    for (const QString &name : {"New folder", "New file", "Copy file", "Move item", "Delete item", "Copy path", "Terminal", "Git status", "Hash file", "Theme"}) {
        QAction *action = toolbar->addAction(name);
        if (name == "New file") action->setShortcut(QKeySequence::New);
        else if (name == "Copy path") action->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C));
        else if (name == "Git status") action->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_G));
        else if (name == "Hash file") action->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_H));
        addAction(action);
        connect(action, &QAction::triggered, this, [this, name] {
            if (name == "Terminal") launchTerminal();
            else if (name == "Git status") runGitStatus();
            else if (name == "Hash file") calculateSelectedHash();
            else if (name == "Theme") setDarkTheme(styleSheet().isEmpty());
            else if (name == "Copy path") QApplication::clipboard()->setText(m_currentPath);
            else if (name == "New folder" || name == "New file") {
                bool ok = false;
                const QString label = name == "New folder" ? "Folder name:" : "File name:";
                const QString item = QInputDialog::getText(this, name, label, QLineEdit::Normal, {}, &ok).trimmed();
                if (!ok || item.isEmpty()) return;
                QString error;
                const QString target = QDir(m_currentPath).filePath(item);
                const bool success = name == "New folder"
                    ? FileOperations::createDirectory(target, &error)
                    : FileOperations::createFile(target, &error);
                if (!success) QMessageBox::warning(this, name, error);

            } else if (name == "Copy file" || name == "Move item" || name == "Delete item") {
                auto *view = qobject_cast<QTableView *>(m_tabs->currentWidget());
                if (!view || view->selectionModel()->selectedRows().isEmpty()) {
                    QMessageBox::information(this, name, "Select an item first.");
                    return;
                }
                const QString source = m_fileModel->filePath(view->selectionModel()->selectedRows().first());
                QString error;
                bool success = false;
                if (name == "Delete item") {
                    if (QMessageBox::question(this, "Confirm permanent deletion",
                        "Permanently delete this item?\n" + source,
                        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes) return;
                    success = FileOperations::removePath(source, &error);
                } else {
                    bool ok = false;
                    const QString destination = QInputDialog::getText(this, name,
                        "Enter full destination path:", QLineEdit::Normal, source + ".copy", &ok).trimmed();
                    if (!ok || destination.isEmpty()) return;
                    if (name == "Copy file") {
                        startAsyncCopy(source, destination);
                        return;
                    }
                    if (name == "Move item") {
                        startAsyncMove(source, destination);
                        return;
                    }
                    success = FileOperations::movePath(source, destination, &error);
                }
                if (!success) QMessageBox::warning(this, name, error);

            }
        });
    }
    layout->addWidget(toolbar);

    auto *newTabAction = new QAction("New tab", this);
    newTabAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_T));
    addAction(newTabAction);
    connect(newTabAction, &QAction::triggered, this, [this] { addTab(m_currentPath); });

    auto *closeTabAction = new QAction("Close tab", this);
    closeTabAction->setShortcut(QKeySequence::Close);
    addAction(closeTabAction);
    connect(closeTabAction, &QAction::triggered, this, [this] {
        if (m_tabs->count() <= 1) return;
        const int index = m_tabs->currentIndex();
        QWidget *page = m_tabs->widget(index);
        m_tabs->removeTab(index);
        page->deleteLater();
    });

    auto *splitter = new QSplitter(Qt::Horizontal, central);
    splitter->setObjectName("mainSplitter");
    QSettings uiSettings;
    if (uiSettings.contains("window/splitterState"))
        splitter->restoreState(uiSettings.value("window/splitterState").toByteArray());
    m_sidebar = new QTreeView(splitter);
    m_sidebar->setModel(m_fileModel);
    m_sidebar->setRootIndex(m_fileModel->index(QDir::rootPath()));
    m_sidebar->setHeaderHidden(true);
    for (int i = 1; i < m_fileModel->columnCount(); ++i) m_sidebar->hideColumn(i);
    m_sidebar->setMinimumWidth(210);

    m_tabs = new QTabWidget(splitter);
    m_tabs->setObjectName("directoryTabs");
    m_tabs->setTabsClosable(true);
    m_tabs->setMovable(true);
    connect(m_tabs, &QTabWidget::tabCloseRequested, this, [this](int index) {
        if (m_tabs->count() <= 1) return;
        QWidget *page = m_tabs->widget(index);
        m_tabs->removeTab(index);
        page->deleteLater();
    });
    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int index) {
        if (index < 0) return;
        auto *view = qobject_cast<QTableView *>(m_tabs->widget(index));
        if (!view) return;
        m_currentPath = view->property("directoryPath").toString();
        m_address->setText(m_currentPath);
        m_status->setText(m_currentPath);
        m_search->clear();
        for (int row = 0; row < view->model()->rowCount(); ++row)
            view->setRowHidden(row, false);
    });
    splitter->addWidget(m_sidebar);
    splitter->addWidget(m_tabs);
    splitter->setStretchFactor(1, 1);
    layout->addWidget(splitter, 1);

    m_status = new QLabel("Ready", central);
    layout->addWidget(m_status);
    setCentralWidget(central);

    connect(back, &QPushButton::clicked, this, [this] {
        auto *view = qobject_cast<QTableView *>(m_tabs->currentWidget());
        if (!view) return;
        QStringList history = view->property("navigationHistory").toStringList();
        int index = view->property("navigationHistoryIndex").toInt();
        if (index <= 0 || index >= history.size()) return;
        --index;
        view->setProperty("navigationHistoryIndex", index);
        navigate(history.at(index), false);
    });
    connect(forward, &QPushButton::clicked, this, [this] {
        auto *view = qobject_cast<QTableView *>(m_tabs->currentWidget());
        if (!view) return;
        const QStringList history = view->property("navigationHistory").toStringList();
        int index = view->property("navigationHistoryIndex").toInt();
        if (index < 0 || index + 1 >= history.size()) return;
        ++index;
        view->setProperty("navigationHistoryIndex", index);
        navigate(history.at(index), false);
    });
    connect(up, &QPushButton::clicked, this, [this] { navigate(QDir(m_currentPath).absoluteFilePath("..")); });
    connect(m_address, &QLineEdit::returnPressed, this, [this] { navigate(m_address->text()); });
    connect(newTab, &QPushButton::clicked, this, [this] { addTab(m_currentPath); });
    connect(m_sidebar, &QTreeView::doubleClicked, this, [this](const QModelIndex &index) {
        if (m_fileModel->isDir(index)) navigate(m_fileModel->filePath(index));
        else QDesktopServices::openUrl(QUrl::fromLocalFile(m_fileModel->filePath(index)));
    });
    connect(m_search, &QLineEdit::returnPressed, this, [this] {
        const QString term = m_search->text().trimmed();
        auto *view = qobject_cast<QTableView *>(m_tabs->currentWidget());
        if (!view) return;
        for (int row = 0; row < view->model()->rowCount(); ++row) {
            const QModelIndex index = view->model()->index(row, 0);
            const bool matches = term.isEmpty()
                || index.data().toString().contains(term, Qt::CaseInsensitive);
            view->setRowHidden(row, !matches);
        }
    });
}

void MainWindow::addTab(const QString &path)
{
    auto *view = new QTableView(m_tabs);
    view->setModel(m_fileModel);
    view->setRootIndex(m_fileModel->index(path));
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->setAlternatingRowColors(true);
    view->setSortingEnabled(true);
    view->horizontalHeader()->setStretchLastSection(true);
    view->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(view, &QTableView::doubleClicked, this, [this, view](const QModelIndex &index) {
        const QString path = m_fileModel->filePath(index);
        if (m_fileModel->isDir(index)) navigate(path);
        else QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    });
    connect(view, &QWidget::customContextMenuRequested, this, &MainWindow::showContextMenu);
    const QString absolutePath = QDir(path).absolutePath();
    view->setProperty("directoryPath", absolutePath);
    view->setProperty("navigationHistory", QStringList{absolutePath});
    view->setProperty("navigationHistoryIndex", 0);
    const int index = m_tabs->addTab(view, QFileInfo(absolutePath).fileName().isEmpty()
        ? absolutePath : QFileInfo(absolutePath).fileName());
    m_tabs->setCurrentIndex(index);
}

void MainWindow::navigate(const QString &path, bool recordHistory)
{
    const QString absolute = QDir(path).absolutePath();
    if (!QFileInfo(absolute).isDir()) {
        m_status->setText("Folder not found or access denied: " + absolute);
        return;
    }
    m_currentPath = absolute;
    if (auto *view = qobject_cast<QTableView *>(m_tabs->currentWidget())) {
        QStringList history = view->property("navigationHistory").toStringList();
        int historyIndex = view->property("navigationHistoryIndex").toInt();
        if (recordHistory) {
            while (history.size() > historyIndex + 1) history.removeLast();
            if (history.isEmpty() || history.last() != absolute) history.append(absolute);
            historyIndex = history.size() - 1;
            view->setProperty("navigationHistory", history);
            view->setProperty("navigationHistoryIndex", historyIndex);
        }
        view->setRootIndex(m_fileModel->index(absolute));
        view->setProperty("directoryPath", absolute);
        const QString tabName = QFileInfo(absolute).fileName().isEmpty()
            ? absolute : QFileInfo(absolute).fileName();
        m_tabs->setTabText(m_tabs->currentIndex(), tabName);
    } else {
        addTab(absolute);
    }
    m_status->setText(absolute);
}

void MainWindow::showContextMenu(const QPoint &position)
{
    auto *view = qobject_cast<QTableView *>(sender());
    if (!view) return;
    const QModelIndex index = view->indexAt(position);
    QMenu menu(this);
    QAction *open = menu.addAction("Open");
    QAction *copy = menu.addAction("Copy full path");
    QAction *hash = menu.addAction("Calculate SHA-256");
    QAction *chosen = menu.exec(view->viewport()->mapToGlobal(position));
    const QString path = index.isValid() ? m_fileModel->filePath(index) : QString();
    if (chosen == open && !path.isEmpty()) {
        if (QFileInfo(path).isDir()) navigate(path);
        else QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    } else if (chosen == copy && !path.isEmpty()) QApplication::clipboard()->setText(path);
    else if (chosen == hash && !path.isEmpty()) {
        startAsyncHash(path);
    }
}


void MainWindow::startAsyncCopy(const QString &source, const QString &destination, quint64 existingTaskId)
{
    if (m_operationQueue->activeTaskId() != 0
        && m_operationQueue->activeTaskId() != existingTaskId) {
        if (!existingTaskId)
            m_operationQueue->enqueue(FileOperationQueue::Type::Copy, source, destination);
        return;
    }
    m_copyTaskId = existingTaskId ? existingTaskId
        : m_operationQueue->enqueue(FileOperationQueue::Type::Copy, source, destination);
    if (m_operationQueue->activeTaskId() == 0)
        m_operationQueue->startNext();
    if (m_copyThread && m_copyThread->isRunning()) {
        QMessageBox::information(this, "Copy file", "A copy operation is already running.");
        return;
    }

    auto *dialog = new QProgressDialog("Preparing copy...", "Cancel", 0, 1000, this);
    dialog->setObjectName("copyProgressDialog");
    dialog->setWindowTitle("NEXUS Explorer — Copy");
    dialog->setWindowModality(Qt::NonModal);
    dialog->setMinimumDuration(0);
    dialog->setAutoClose(false);
    dialog->setAutoReset(false);

    m_copyThread = new QThread(this);
    m_copyWorker = new CopyWorker(source, destination);
    m_copyWorker->moveToThread(m_copyThread);

    connect(m_copyThread, &QThread::started, m_copyWorker, &CopyWorker::run);
    connect(dialog, &QProgressDialog::canceled, this, [worker = m_copyWorker] { worker->cancel(); });
    connect(m_copyWorker, &CopyWorker::progressChanged, this,
            [this, dialog](qint64 copied, qint64 total) {
        m_operationQueue->updateProgress(m_copyTaskId, copied, total);
        if (total <= 0) {
            dialog->setRange(0, 0);
            dialog->setLabelText("Copying empty files and directory entries...");
            return;
        }
        dialog->setRange(0, 1000);
        const int value = static_cast<int>((static_cast<long double>(copied) * 1000.0L) / total);
        dialog->setValue(qBound(0, value, 1000));
        dialog->setLabelText(QString("Copying... %1 / %2 bytes")
            .arg(copied).arg(total));
    });
    connect(m_copyWorker, &CopyWorker::finished, this,
            [this, dialog](bool success, const QString &error) {
        m_operationQueue->finish(m_copyTaskId, success, error);
        dialog->reset();
        dialog->deleteLater();
        if (success) {
            m_status->setText("Copy completed.");
        } else if (error.contains("cancelled", Qt::CaseInsensitive)) {
            m_status->setText("Copy cancelled.");
        } else {
            m_status->setText("Copy failed.");
            QMessageBox::warning(this, "Copy file", error);
        }
        m_copyWorker = nullptr;
    });
    connect(m_copyWorker, &CopyWorker::finished, m_copyThread, &QThread::quit, Qt::DirectConnection);
    connect(m_copyThread, &QThread::finished, m_copyWorker, &QObject::deleteLater);
    connect(m_copyThread, &QThread::finished, this, [this] {
        if (m_copyThread) {
            m_copyThread->deleteLater();
            m_copyThread = nullptr;
        }
        QTimer::singleShot(0, this, &MainWindow::startNextQueuedOperation);
    });
    m_copyThread->start();
    dialog->show();
}

void MainWindow::startAsyncMove(const QString &source, const QString &destination, quint64 existingTaskId)
{
    if (m_operationQueue->activeTaskId() != 0
        && m_operationQueue->activeTaskId() != existingTaskId) {
        if (!existingTaskId)
            m_operationQueue->enqueue(FileOperationQueue::Type::Move, source, destination);
        return;
    }
    m_moveTaskId = existingTaskId ? existingTaskId
        : m_operationQueue->enqueue(FileOperationQueue::Type::Move, source, destination);
    if (m_operationQueue->activeTaskId() == 0)
        m_operationQueue->startNext();
    if (m_moveThread && m_moveThread->isRunning()) {
        QMessageBox::information(this, "Move item", "A move operation is already running.");
        return;
    }

    auto *dialog = new QProgressDialog("Preparing move...", "Cancel", 0, 1000, this);
    dialog->setObjectName("moveProgressDialog");
    dialog->setWindowTitle("NEXUS Explorer — Move");
    dialog->setWindowModality(Qt::WindowModal);
    dialog->setMinimumDuration(0);
    dialog->setAutoClose(false);
    dialog->setAutoReset(false);

    m_moveThread = new QThread(this);
    m_moveWorker = new MoveWorker(source, destination);
    m_moveWorker->moveToThread(m_moveThread);

    connect(m_moveThread, &QThread::started, m_moveWorker, &MoveWorker::run);
    connect(dialog, &QProgressDialog::canceled, this, [worker = m_moveWorker] {
        worker->cancel();
    });
    connect(m_moveWorker, &MoveWorker::progressChanged, this,
            [this, dialog](qint64 processed, qint64 total) {
        m_operationQueue->updateProgress(m_moveTaskId, processed, total);
        if (total <= 0) {
            dialog->setRange(0, 0);
            dialog->setLabelText("Moving empty files and directory entries...");
            return;
        }
        dialog->setRange(0, 1000);
        const int value = static_cast<int>(
            (static_cast<long double>(processed) * 1000.0L) / total);
        dialog->setValue(qBound(0, value, 1000));
        dialog->setLabelText(QString("Moving... %1 / %2 bytes").arg(processed).arg(total));
    });
    connect(m_moveWorker, &MoveWorker::finished, this,
            [this, dialog](bool success, const QString &error) {
        m_operationQueue->finish(m_moveTaskId, success, error);
        dialog->reset();
        dialog->deleteLater();
        m_moveWorker = nullptr;
        if (success) {
            m_status->setText("Move completed.");
        } else if (error.contains("cancelled", Qt::CaseInsensitive)) {
            m_status->setText("Move cancelled.");
        } else {
            m_status->setText("Move failed.");
            QMessageBox::warning(this, "Move item", error);
        }
    });
    connect(m_moveWorker, &MoveWorker::finished, m_moveThread, &QThread::quit,
            Qt::DirectConnection);
    connect(m_moveThread, &QThread::finished, m_moveWorker, &QObject::deleteLater);
    connect(m_moveThread, &QThread::finished, this, [this] {
        if (m_moveThread) {
            m_moveThread->deleteLater();
            m_moveThread = nullptr;
        }
        QTimer::singleShot(0, this, &MainWindow::startNextQueuedOperation);
    });

    m_moveThread->start();
    dialog->show();
}

void MainWindow::startNextQueuedOperation()
{
    if (!m_operationQueue || m_operationQueue->activeTaskId() != 0)
        return;
    if (!m_operationQueue->startNext())
        return;

    const quint64 id = m_operationQueue->activeTaskId();
    const auto task = m_operationQueue->task(id);
    switch (task.type) {
    case FileOperationQueue::Type::Copy:
        startAsyncCopy(task.source, task.destination, id);
        break;
    case FileOperationQueue::Type::Move:
        startAsyncMove(task.source, task.destination, id);
        break;
    case FileOperationQueue::Type::Hash:
        startAsyncHash(task.source, id);
        break;
    case FileOperationQueue::Type::Delete:
        m_operationQueue->finish(id, false, "Delete worker is not implemented yet.");
        QTimer::singleShot(0, this, &MainWindow::startNextQueuedOperation);
        break;
    }
}

void MainWindow::calculateSelectedHash()
{
    auto *view = qobject_cast<QTableView *>(m_tabs->currentWidget());
    if (!view || view->selectionModel()->selectedRows().isEmpty()) {
        QMessageBox::information(this, "Hash file", "Select a file first.");
        return;
    }
    const QString path = m_fileModel->filePath(view->selectionModel()->selectedRows().first());
    if (!QFileInfo(path).isFile()) {
        QMessageBox::information(this, "Hash file", "Select a regular file first.");
        return;
    }
    startAsyncHash(path);
}

void MainWindow::startAsyncHash(const QString &filePath, quint64 existingTaskId)
{
    if (!QFileInfo(filePath).isFile()) {
        if (existingTaskId)
            m_operationQueue->finish(existingTaskId, false, "Source file no longer exists.");
        else
            QMessageBox::information(this, "SHA-256", "Select a regular file to calculate its hash.");
        return;
    }
    if (m_operationQueue->activeTaskId() != 0
        && m_operationQueue->activeTaskId() != existingTaskId) {
        if (!existingTaskId)
            m_operationQueue->enqueue(FileOperationQueue::Type::Hash, filePath);
        return;
    }
    m_hashTaskId = existingTaskId ? existingTaskId
        : m_operationQueue->enqueue(FileOperationQueue::Type::Hash, filePath);
    if (m_operationQueue->activeTaskId() == 0)
        m_operationQueue->startNext();
    if (m_hashThread && m_hashThread->isRunning()) {
        QMessageBox::information(this, "SHA-256", "A hash operation is already running.");
        return;
    }

    auto *dialog = new QProgressDialog("Preparing SHA-256...", "Cancel", 0, 1000, this);
    dialog->setObjectName("hashProgressDialog");
    dialog->setWindowTitle("NEXUS Explorer — SHA-256");
    dialog->setWindowModality(Qt::WindowModal);
    dialog->setMinimumDuration(0);
    dialog->setAutoClose(false);
    dialog->setAutoReset(false);

    m_hashThread = new QThread(this);
    m_hashWorker = new HashWorker(filePath);
    m_hashWorker->moveToThread(m_hashThread);

    connect(m_hashThread, &QThread::started, m_hashWorker, &HashWorker::run);
    connect(dialog, &QProgressDialog::canceled, this, [worker = m_hashWorker] {
        worker->cancel();
    });
    connect(m_hashWorker, &HashWorker::progressChanged, this,
            [this, dialog](qint64 processed, qint64 total) {
        m_operationQueue->updateProgress(m_hashTaskId, processed, total);
        if (total <= 0) {
            dialog->setRange(0, 0);
            dialog->setLabelText("Hashing empty file...");
            return;
        }
        dialog->setRange(0, 1000);
        const int value = static_cast<int>(
            (static_cast<long double>(processed) * 1000.0L) / total);
        dialog->setValue(qBound(0, value, 1000));
        dialog->setLabelText(QString("Hashing... %1 / %2 bytes").arg(processed).arg(total));
    });
    connect(m_hashWorker, &HashWorker::finished, this,
            [this, dialog, filePath](bool success, const QString &digest, const QString &error) {
        m_operationQueue->finish(m_hashTaskId, success, error);
        dialog->reset();
        dialog->deleteLater();
        m_hashWorker = nullptr;
        if (success) {
            m_status->setText("SHA-256 calculated.");
            QMessageBox::information(this, "SHA-256",
                QFileInfo(filePath).fileName() + "\n" + digest);
        } else if (error.contains("cancelled", Qt::CaseInsensitive)) {
            m_status->setText("Hash cancelled.");
        } else {
            m_status->setText("Hash failed.");
            QMessageBox::warning(this, "SHA-256", error);
        }
    });
    connect(m_hashWorker, &HashWorker::finished, m_hashThread, &QThread::quit,
            Qt::DirectConnection);
    connect(m_hashThread, &QThread::finished, m_hashWorker, &QObject::deleteLater);
    connect(m_hashThread, &QThread::finished, this, [this] {
        if (m_hashThread) {
            m_hashThread->deleteLater();
            m_hashThread = nullptr;
        }
        QTimer::singleShot(0, this, &MainWindow::startNextQueuedOperation);
    });

    m_hashThread->start();
    dialog->show();
}

void MainWindow::launchTerminal()
{
#ifdef Q_OS_WIN
    const QString program = "powershell.exe";
    const QStringList args = {"-NoExit"};
#else
    const QString program = "x-terminal-emulator";
    const QStringList args = {};
#endif
    if (!QProcess::startDetached(program, args, m_currentPath))
        QMessageBox::warning(this, "Terminal", "Could not start the terminal.");
}

void MainWindow::runGitStatus()
{
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process](int code) {
        const QString output = QString::fromLocal8Bit(process->readAllStandardOutput()) +
                               QString::fromLocal8Bit(process->readAllStandardError());
        QMessageBox::information(this, "Git status", output.isEmpty() ? QString("Git exited with code %1").arg(code) : output);
        process->deleteLater();
    });
    process->setWorkingDirectory(m_currentPath);
    process->start("git", {"status", "--short", "--branch"});
    if (!process->waitForStarted(1500)) {
        process->deleteLater();
        QMessageBox::warning(this, "Git status", "Git could not be started. Is Git installed?");
    }
}

void MainWindow::createDeveloperDock()
{
    auto *dock = new QDockWidget("Developer tools", this);
    auto *panel = new QWidget(dock);
    auto *layout = new QVBoxLayout(panel);
    for (const QString &tool : {"Open CMake project", "Build project", "Run tests", "Asset inspector"}) {
        auto *button = new QPushButton(tool, panel);
        layout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, tool] {
            if (tool == "Open CMake project") {
                const QString file = QDir(m_currentPath).filePath("CMakeLists.txt");
                if (QFileInfo::exists(file)) QDesktopServices::openUrl(QUrl::fromLocalFile(file));
                else QMessageBox::information(this, tool, "No CMakeLists.txt in the current folder.");
            } else if (tool == "Build project" || tool == "Run tests") {
                const QStringList args = tool == "Build project" ? QStringList{"--build", "build"} : QStringList{"--test-dir", "build", "--output-on-failure"};
                auto *p = new QProcess(this);
                p->setWorkingDirectory(m_currentPath);
                connect(p, &QProcess::finished, this, [this, p](int code) {
                    QMessageBox::information(this, "Build / Test output",
                        QString::fromLocal8Bit(p->readAllStandardOutput()) +
                        QString::fromLocal8Bit(p->readAllStandardError()) +
                        QString("\nExit code: %1").arg(code));
                    p->deleteLater();
                });
                p->start("cmake", args);
                if (!p->waitForStarted(1500)) { p->deleteLater(); QMessageBox::warning(this, tool, "Could not start CMake."); }
            } else {
                QMessageBox::information(this, tool, "Select an asset file in the file list to inspect its metadata.");
            }
        });
    }
    layout->addStretch();
    dock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MainWindow::setDarkTheme(bool enabled)
{
    if (enabled) setStyleSheet(
        "QMainWindow,QWidget{background:#202020;color:#f3f3f3;}"
        "QLineEdit,QTableView,QTreeView{background:#2b2b2b;color:#f3f3f3;border:1px solid #3b3b3b;border-radius:7px;padding:5px;}"
        "QPushButton,QToolBar{background:#303030;color:#f3f3f3;border:1px solid #414141;border-radius:7px;padding:7px;}"
        "QPushButton:hover{background:#3b3b3b;} QHeaderView::section{background:#303030;padding:6px;border:0;}"
        "QTabBar::tab{background:#303030;padding:8px 14px;border-radius:6px;} QTabBar::tab:selected{background:#454545;}"
        "QDockWidget::title{background:#303030;padding:7px;}");
    else setStyleSheet({});
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_copyWorker && m_copyThread && m_copyThread->isRunning()) {
        m_copyWorker->cancel();
        m_copyThread->quit();
        m_copyThread->wait();
        m_copyWorker = nullptr;
        m_copyThread = nullptr;
    }
    if (m_hashWorker && m_hashThread && m_hashThread->isRunning()) {
        m_hashWorker->cancel();
        m_hashThread->quit();
        m_hashThread->wait();
        m_hashWorker = nullptr;
        m_hashThread = nullptr;
    }
    if (m_moveWorker && m_moveThread && m_moveThread->isRunning()) {
        m_moveWorker->cancel();
        m_moveThread->quit();
        m_moveThread->wait();
        m_moveWorker = nullptr;
        m_moveThread = nullptr;
    }
    QSettings settings;
    settings.setValue("window/geometry", saveGeometry());
    settings.setValue("navigation/lastDirectory", m_currentPath);
    settings.setValue("appearance/darkTheme", !styleSheet().isEmpty());
    if (auto *splitter = findChild<QSplitter *>("mainSplitter"))
        settings.setValue("window/splitterState", splitter->saveState());
    settings.sync();
    QMainWindow::closeEvent(event);
}
