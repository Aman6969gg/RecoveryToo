#pragma once

#include <QObject>
#include <QVector>
#include <functional>
#include <atomic>
#include <array>
#include <vector>
#include "FileSignature.h"
#include "SignatureDatabase.h"
#include "../disk/DiskManager.h"

struct CarvedFile {
    QString  extension;
    QString  mimeType;
    QString  signatureName;
    qint64   startOffset{0};
    qint64   endOffset{0};
    qint64   size{0};
    double   confidence{0.0};
    bool     hasFooter{false};
    QString  outputPath;
};

using CarvingCallback = std::function<void(const CarvedFile&)>;

// ─────────────────────────────────────────────────────────────────────────────
// CarvingEngine
//
// Cancel/pause design:
//   The engine owns its own m_cancelled / m_paused atomics by default.
//   Callers can also inject external atomics via setControlFlags() so that
//   a parent worker's cancel() call immediately stops the engine without
//   needing a separate carver.cancel() call.
// ─────────────────────────────────────────────────────────────────────────────

class CarvingEngine : public QObject
{
    Q_OBJECT

public:
    explicit CarvingEngine(DiskManager* disk, QObject* parent = nullptr);

    // Inject external control flags — the engine will read these instead of
    // its own internal ones. Call before startCarving().
    void setControlFlags(std::atomic<bool>* cancelled, std::atomic<bool>* paused);

    void startCarving(qint64 startOffset = 0,
                      qint64 endOffset   = 0,
                      const CarvingCallback& callback = nullptr);

    // These operate on whichever flags are active (own or injected)
    void pause()  { m_cancelledPtr->store(false); m_pausedPtr->store(true);  }
    void resume() { m_pausedPtr->store(false); }
    void cancel() { m_cancelledPtr->store(true); m_pausedPtr->store(false); }

    bool isPaused()    const { return m_pausedPtr->load(); }
    bool isCancelled() const { return m_cancelledPtr->load(); }

signals:
    void progress(qint64 bytesScanned, qint64 totalBytes);
    void fileFound(const CarvedFile& file);
    void finished(int totalFound);

private:
    void buildLookupTable();

    void scanRange(qint64 start, qint64 end,
                   const CarvingCallback& cb,
                   std::atomic<qint64>& totalScanned,
                   qint64 totalBytes);

    void processChunk(const QByteArray& chunk,
                      qint64 chunkOffset,
                      const QVector<FileSignature>& sigs,
                      const CarvingCallback& cb);

    DiskManager* m_disk;

    // Own flags (used when no external flags are injected)
    std::atomic<bool> m_cancelledOwn{false};
    std::atomic<bool> m_pausedOwn{false};

    // Active pointers — point to own flags by default, or injected ones
    std::atomic<bool>* m_cancelledPtr{&m_cancelledOwn};
    std::atomic<bool>* m_pausedPtr{&m_pausedOwn};

    std::array<std::vector<int>, 256> m_byFirstByte;

    static constexpr qint64 kChunkSize   = 8LL * 1024 * 1024;
    static constexpr int    kOverlapSize = 64;
};
