#pragma once

#include <QObject>
#include <QString>
#include <atomic>

class HashWorker final : public QObject
{
    Q_OBJECT
public:
    explicit HashWorker(QString filePath);

public slots:
    void run();
    void cancel();

signals:
    void progressChanged(qint64 processedBytes, qint64 totalBytes);
    void finished(bool success, const QString &digest, const QString &error);

private:
    QString m_filePath;
    std::atomic_bool m_cancelled{false};
};
