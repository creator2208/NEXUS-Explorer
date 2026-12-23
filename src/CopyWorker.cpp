#include "CopyWorker.h"

#include <utility>

CopyWorker::CopyWorker(QString source, QString destination)
    : m_source(std::move(source)), m_destination(std::move(destination))
{
}

void CopyWorker::run()
{
    QString error;
    const bool success = FileOperations::copyPathWithProgress(
        m_source, m_destination,
        [this](qint64 copied, qint64 total) {
            emit progressChanged(copied, total);
            return !m_cancelled.load(std::memory_order_relaxed);
        }, &error);
    emit finished(success, error);
}

void CopyWorker::cancel()
{
    m_cancelled.store(true, std::memory_order_relaxed);
}
