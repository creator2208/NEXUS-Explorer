#include "HashWorker.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>

#include <utility>

HashWorker::HashWorker(QString filePath)
    : m_filePath(std::move(filePath))
{
}

void HashWorker::run()
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        emit finished(false, {}, file.errorString());
        return;
    }

    const qint64 total = file.size();
    QCryptographicHash hash(QCryptographicHash::Sha256);
    qint64 processed = 0;
    emit progressChanged(0, total);

    while (!file.atEnd()) {
        if (m_cancelled.load(std::memory_order_relaxed)) {
            emit finished(false, {}, QStringLiteral("Hash cancelled."));
            return;
        }

        const QByteArray chunk = file.read(1024 * 1024);
        if (chunk.isEmpty() && file.error() != QFileDevice::NoError) {
            emit finished(false, {}, file.errorString());
            return;
        }
        if (chunk.isEmpty())
            break;

        hash.addData(chunk);
        processed += chunk.size();
        emit progressChanged(processed, total);
    }

    if (m_cancelled.load(std::memory_order_relaxed)) {
        emit finished(false, {}, QStringLiteral("Hash cancelled."));
        return;
    }

    emit finished(true, QString::fromLatin1(hash.result().toHex()), {});
}

void HashWorker::cancel()
{
    m_cancelled.store(true, std::memory_order_relaxed);
}
