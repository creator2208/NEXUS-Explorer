#pragma once

#include "FileOperations.h"

#include <QObject>
#include <atomic>

class MoveWorker final : public QObject
{
    Q_OBJECT
public:
    MoveWorker(QString source, QString destination);

public slots:
    void run();
    void cancel();

signals:
    void progressChanged(qint64 processedBytes, qint64 totalBytes);
    void finished(bool success, const QString &error);

private:
    QString m_source;
    QString m_destination;
    std::atomic_bool m_cancelled{false};
};
