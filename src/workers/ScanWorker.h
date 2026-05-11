#pragma once

#include <QObject>
#include <QRunnable>
#include <memory>
#include "../core/ScanSession.h"
#include "../disk/DiskManager.h"
#include "../extfs/Ext4Parser.h"
#include "../carving/CarvingEngine.h"
#include "../recovery/RecoveryManager.h"

// ─────────────────────────────────────────────────────────────────────────────
// ScanWorker — QRunnable that runs the full scan pipeline off the UI thread
//
// Threading model:
//   ScanWorker is submitted to QThreadPool::globalInstance().
//   It owns the Ext4Parser and CarvingEngine.
//   Results are emitted via Qt signals (queued connection to UI).
//   The UI thread never blocks.
// ─────────────────────────────────────────────────────────────────────────────

class ScanWorker : public QObject, public QRunnable
{
    Q_OBJECT

public:
    explicit ScanWorker(DiskManager* disk, ScanSession session, QObject* parent = nullptr);

    void run() override;

    void pause()  { m_paused.store(true);  }
    void resume() { m_paused.store(false); }
    void cancel() { m_cancelled.store(true); }

    bool isCancelled() const { return m_cancelled.load(); }
    bool isPaused()    const { return m_paused.load(); }

signals:
    void started();
    void progress(int percent, qint64 bytesScanned, qint64 totalBytes);
    void fileFound(const QString& path, const QString& type, qint64 size);
    void finished(int totalFiles, bool wasCancelled);
    void errorOccurred(const QString& message);
    void statusMessage(const QString& message);

private:
    void runExt4Scan();
    void runCarvingScan();

    DiskManager*        m_disk;
    ScanSession         m_session;
    std::atomic<bool>   m_paused{false};
    std::atomic<bool>   m_cancelled{false};
};
