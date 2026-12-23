#include "FileOperationQueue.h"

#include <algorithm>

FileOperationQueue::FileOperationQueue(QObject *parent)
    : QObject(parent)
{
}

quint64 FileOperationQueue::enqueue(Type type, const QString &source, const QString &destination)
{
    Task item;
    item.id = m_nextId++;
    item.type = type;
    item.source = source;
    item.destination = destination;
    m_tasks.insert(item.id, item);
    m_order.append(item.id);
    emit taskAdded(item.id);
    emit queueChanged();
    return item.id;
}

bool FileOperationQueue::startNext()
{
    if (m_activeId != 0)
        return false;
    for (quint64 id : m_order) {
        auto it = m_tasks.find(id);
        if (it == m_tasks.end() || it->state != State::Queued)
            continue;
        it->state = State::Running;
        m_activeId = id;
        emit taskUpdated(id);
        emit queueChanged();
        return true;
    }
    return false;
}

bool FileOperationQueue::updateProgress(quint64 id, qint64 processedBytes, qint64 totalBytes)
{
    auto it = m_tasks.find(id);
    if (it == m_tasks.end() || it->state != State::Running || id != m_activeId)
        return false;
    it->totalBytes = qMax<qint64>(0, totalBytes);
    it->processedBytes = qBound<qint64>(0, processedBytes, it->totalBytes);
    emit taskUpdated(id);
    return true;
}

bool FileOperationQueue::finish(quint64 id, bool success, const QString &error)
{
    auto it = m_tasks.find(id);
    if (it == m_tasks.end() || it->state != State::Running || id != m_activeId)
        return false;
    it->state = success ? State::Completed
        : (error.contains(QStringLiteral("cancelled"), Qt::CaseInsensitive)
               ? State::Cancelled : State::Failed);
    it->error = error;
    if (success && it->totalBytes > 0)
        it->processedBytes = it->totalBytes;
    m_activeId = 0;
    emit taskUpdated(id);
    emit taskFinished(id, it->state);
    emit queueChanged();
    return true;
}

bool FileOperationQueue::retry(quint64 id)
{
    auto it = m_tasks.find(id);
    if (it == m_tasks.end() || (it->state != State::Failed && it->state != State::Cancelled)
        || m_activeId != 0)
        return false;
    it->state = State::Queued;
    it->error.clear();
    it->processedBytes = 0;
    it->totalBytes = 0;
    emit taskUpdated(id);
    emit queueChanged();
    return true;
}

int FileOperationQueue::clearFinished()
{
    if (m_activeId != 0)
        return 0;
    int removed = 0;
    for (auto it = m_order.begin(); it != m_order.end();) {
        const auto taskIt = m_tasks.constFind(*it);
        if (taskIt != m_tasks.cend() && taskIt->state != State::Queued
            && taskIt->state != State::Running) {
            m_tasks.remove(*it);
            it = m_order.erase(it);
            ++removed;
        } else {
            ++it;
        }
    }
    if (removed > 0)
        emit queueChanged();
    return removed;
}

bool FileOperationQueue::cancel(quint64 id)
{
    auto it = m_tasks.find(id);
    if (it == m_tasks.end() || it->state != State::Queued)
        return false;
    it->state = State::Cancelled;
    it->error = QStringLiteral("Cancelled before execution.");
    emit taskUpdated(id);
    emit taskFinished(id, it->state);
    emit queueChanged();
    return true;
}

QList<FileOperationQueue::Task> FileOperationQueue::tasks() const
{
    QList<Task> result;
    result.reserve(m_order.size());
    for (quint64 id : m_order) {
        const auto it = m_tasks.constFind(id);
        if (it != m_tasks.cend())
            result.append(it.value());
    }
    return result;
}

FileOperationQueue::Task FileOperationQueue::task(quint64 id) const
{
    return m_tasks.value(id);
}

quint64 FileOperationQueue::activeTaskId() const
{
    return m_activeId;
}

int FileOperationQueue::queuedCount() const
{
    return static_cast<int>(std::count_if(m_order.cbegin(), m_order.cend(), [this](quint64 id) {
        return m_tasks.value(id).state == State::Queued;
    }));
}
