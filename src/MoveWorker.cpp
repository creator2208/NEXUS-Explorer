#include "MoveWorker.h"

#include <utility>

MoveWorker::MoveWorker(QString source, QString destination)
    : m_source(std::move(source)), m_destination(std::move(destination))
{
}

void MoveWorker::run()
{
    QString error;
    const bool success = FileOperations::movePathWithProgress(
        m_source, m_destination,
        [this](qint64 processed, qint64 total) {
            emit progressChanged(processed, total);
            return !m_cancelled.load(std::memory_order_relaxed);
        }, &error);
    emit finished(success, error);
}

void MoveWorker::cancel()
{
    m_cancelled.store(true, std::memory_order_relaxed);
}
