#pragma once
#include <QObject>
#include <QRunnable>
#include <QVector>
#include "../extfs/InodeScanner.h"
#include "../extfs/SuperblockParser.h"
#include "../recovery/RecoveryManager.h"
#include "../disk/DiskManager.h"

class RecoveryWorker : public QObject, public QRunnable {
    Q_OBJECT
public:
    explicit RecoveryWorker(DiskManager* disk, QVector<RecoveredInode> inodes,
                             const QString& outputDir, const ParsedSuperblock& sb,
                             QObject* parent = nullptr);
    void run() override;
signals:
    void fileRecovered(const QString& path);
    void finished(int count);
private:
    DiskManager*            m_disk;
    QVector<RecoveredInode> m_inodes;
    QString                 m_outputDir;
    ParsedSuperblock        m_sb;
};
