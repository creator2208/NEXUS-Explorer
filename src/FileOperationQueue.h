#pragma once

#include <QObject>
#include <QHash>
#include <QList>
#include <QString>

class FileOperationQueue final : public QObject
{
    Q_OBJECT
public:
    enum class Type { Copy, Move, Hash, Delete };
    Q_ENUM(Type)
    enum class State { Queued, Running, Completed, Failed, Cancelled };
    Q_ENUM(State)

    struct Task {
        quint64 id = 0;
        Type type = Type::Copy;
        State state = State::Queued;
        QString source;
        QString destination;
        QString error;
        qint64 processedBytes = 0;
        qint64 totalBytes = 0;
    };

    explicit FileOperationQueue(QObject *parent = nullptr);
    quint64 enqueue(Type type, const QString &source, const QString &destination = {});
    bool startNext();
    bool updateProgress(quint64 id, qint64 processedBytes, qint64 totalBytes);
    bool finish(quint64 id, bool success, const QString &error = {});
    bool cancel(quint64 id);
    bool retry(quint64 id);
    int clearFinished();
    QList<Task> tasks() const;
    Task task(quint64 id) const;
    quint64 activeTaskId() const;
    int queuedCount() const;

signals:
    void taskAdded(quint64 id);
    void taskUpdated(quint64 id);
    void taskFinished(quint64 id, FileOperationQueue::State state);
    void queueChanged();

private:
    QHash<quint64, Task> m_tasks;
    QList<quint64> m_order;
    quint64 m_nextId = 1;
    quint64 m_activeId = 0;
};

Q_DECLARE_METATYPE(FileOperationQueue::Type)
Q_DECLARE_METATYPE(FileOperationQueue::State)
