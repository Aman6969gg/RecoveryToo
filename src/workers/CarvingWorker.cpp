#include "CarvingWorker.h"
#include "Logger.h"

CarvingWorker::CarvingWorker(DiskManager* disk, const QString& outputDir, QObject* parent)
    : QObject(parent), QRunnable(), m_disk(disk), m_outputDir(outputDir)
{ setAutoDelete(false); }

void CarvingWorker::run()
{
    int count = 0;
    CarvingEngine engine(m_disk);
    engine.startCarving(0, 0, [&](const CarvedFile& f) {
        if (!m_cancelled.load()) {
            emit fileFound(f);
            ++count;
        }
    });
    emit finished(count);
}
