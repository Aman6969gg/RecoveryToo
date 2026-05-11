#pragma once
#include <QObject>
#include <QRunnable>
#include "../carving/CarvingEngine.h"
#include "../disk/DiskManager.h"

class CarvingWorker : public QObject, public QRunnable {
    Q_OBJECT
public:
    explicit CarvingWorker(DiskManager* disk, const QString& outputDir,
                            QObject* parent = nullptr);
    void run() override;
    void cancel() { m_cancelled.store(true); }
signals:
    void fileFound(const CarvedFile& file);
    void finished(int count);
private:
    DiskManager*      m_disk;
    QString           m_outputDir;
    std::atomic<bool> m_cancelled{false};
};
