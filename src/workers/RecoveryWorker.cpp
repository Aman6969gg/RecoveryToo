#include "RecoveryWorker.h"

RecoveryWorker::RecoveryWorker(DiskManager* disk, QVector<RecoveredInode> inodes,
                                const QString& outputDir, const ParsedSuperblock& sb,
                                QObject* parent)
    : QObject(parent), QRunnable()
    , m_disk(disk), m_inodes(std::move(inodes)), m_outputDir(outputDir), m_sb(sb)
{ setAutoDelete(false); }

void RecoveryWorker::run()
{
    RecoveryManager mgr(m_disk);
    int count = 0;
    for (const RecoveredInode& inode : m_inodes) {
        mgr.recoverInode(inode, m_outputDir, m_sb);
        ++count;
    }
    emit finished(count);
}
