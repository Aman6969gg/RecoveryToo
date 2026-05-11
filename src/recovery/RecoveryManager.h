#pragma once

#include <QObject>
#include <QVector>
#include <memory>
#include "../extfs/InodeScanner.h"
#include "../carving/CarvingEngine.h"
#include "../disk/DiskManager.h"
#include "../core/ScanSession.h"

// ─────────────────────────────────────────────────────────────────────────────
// RecoveryManager — orchestrates the full recovery pipeline
//
// Coordinates:
//   1. EXT4 inode recovery (fast path)
//   2. Deep carving (slow path)
//   3. File writing to output directory
//   4. SHA256 hashing of recovered files
//   5. Session state management
// ─────────────────────────────────────────────────────────────────────────────

class RecoveryManager : public QObject
{
    Q_OBJECT

public:
    explicit RecoveryManager(DiskManager* disk, QObject* parent = nullptr);

    void startRecovery(ScanSession& session);
    void recoverInode (const RecoveredInode& inode, const QString& outputDir,
                       const ParsedSuperblock& sb);
    void recoverCarved(const CarvedFile& file,      const QString& outputDir);

    void pause()  ;
    void resume() ;
    void cancel() ;

signals:
    void recoveryStarted();
    void fileRecovered(const QString& path, qint64 size);
    void recoveryProgress(int done, int total);
    void recoveryFinished(int count);
    void errorOccurred(const QString& message);

private:
    bool writeInodeData(const RecoveredInode& inode,
                        const QString& outputPath,
                        const ParsedSuperblock& sb);

    DiskManager*        m_disk;
    std::atomic<bool>   m_paused{false};
    std::atomic<bool>   m_cancelled{false};
};
