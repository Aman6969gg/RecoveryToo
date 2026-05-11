#include "CarvingEngine.h"
#include "Logger.h"

#include <QtConcurrent>
#include <QFutureSynchronizer>
#include <QThread>
#include <cstring>   // memcmp
#include <array>

// ─────────────────────────────────────────────────────────────────────────────
// CarvingEngine — optimised deep scan file carver
//
// Performance design:
//   Old approach: chunk.mid() per byte × per signature = heap alloc storm
//   New approach:
//     1. Build a first-byte lookup table at startup:
//        m_byFirstByte[b] = list of signatures whose header starts with byte b
//        This reduces the inner loop from O(s) to O(matches_for_b) ≈ O(1)
//     2. Use memcmp() instead of QByteArray::mid() — zero allocation
//     3. Footer search also uses memcmp
//     4. 8 MB read chunks (was 4 MB) — fewer syscalls
//     5. Progress emitted every 64 MB to reduce signal overhead
// ─────────────────────────────────────────────────────────────────────────────

CarvingEngine::CarvingEngine(DiskManager* disk, QObject* parent)
    : QObject(parent)
    , m_disk(disk)
{
    buildLookupTable();
}

void CarvingEngine::setControlFlags(std::atomic<bool>* cancelled,
                                     std::atomic<bool>* paused)
{
    m_cancelledPtr = cancelled ? cancelled : &m_cancelledOwn;
    m_pausedPtr    = paused    ? paused    : &m_pausedOwn;
}

void CarvingEngine::buildLookupTable()
{
    // Index signatures by their first header byte for O(1) dispatch
    m_byFirstByte.fill({});
    const auto& sigs = SignatureDatabase::instance().signatures();
    for (int i = 0; i < sigs.size(); i++) {
        const FileSignature& sig = sigs[i];
        if (sig.header.isEmpty()) continue;
        // The byte we check at position (i - headerOffset) is header[0]
        // but we index by the byte that appears at position i in the stream,
        // which is header[0] when headerOffset == 0, or the byte at
        // stream[i] = header[0] when headerOffset > 0 we check stream[i - offset]
        // For simplicity: index by header[0] always
        unsigned char firstByte = static_cast<unsigned char>(sig.header[0]);
        m_byFirstByte[firstByte].push_back(i);
    }
}

void CarvingEngine::startCarving(qint64 startOffset,
                                  qint64 endOffset,
                                  const CarvingCallback& callback)
{
    if (!m_disk->isOpen()) {
        LOG_ERROR_CAT("CARVE", "Disk not open");
        return;
    }

    m_cancelledOwn.store(false);
    m_pausedOwn.store(false);

    const qint64 diskSize = m_disk->deviceSize();
    if (endOffset == 0 || endOffset > diskSize)
        endOffset = diskSize;

    const qint64 totalBytes = endOffset - startOffset;

    // ── Thread count strategy ─────────────────────────────────────────────────
    // For disk carving, I/O is the bottleneck — not CPU.
    // Multiple threads reading different disk regions causes head thrashing on
    // HDDs and cache misses on SSDs. Use 1 sequential reader thread for carving.
    // The processChunk() inner loop is CPU-bound and fast enough single-threaded.
    const int threads = 1;

    LOG_INFO_CAT("CARVE", QString("Starting carving: %1 MB, single sequential thread")
                     .arg(totalBytes / (1024*1024)));
    const qint64 rangeSize = totalBytes / threads;

    QFutureSynchronizer<void> sync;
    std::atomic<int>   totalFound{0};
    std::atomic<qint64> totalScanned{0};

    for (int t = 0; t < threads; t++) {
        qint64 rangeStart = startOffset + t * rangeSize;
        qint64 rangeEnd   = (t == threads - 1) ? endOffset : rangeStart + rangeSize;

        // Sector-align
        rangeStart = (rangeStart / 512) * 512;
        rangeEnd   = qMin(endOffset, ((rangeEnd + 511) / 512) * 512);

        auto future = QtConcurrent::run([this, rangeStart, rangeEnd, totalBytes,
                                          &callback, &totalFound, &totalScanned]() {
            scanRange(rangeStart, rangeEnd, [&](const CarvedFile& f) {
                ++totalFound;
                if (callback) callback(f);
                emit fileFound(f);
            }, totalScanned, totalBytes);
        });
        sync.addFuture(future);
    }

    sync.waitForFinished();

    LOG_INFO_CAT("CARVE", QString("Carving complete: %1 files found").arg(totalFound.load()));
    emit finished(totalFound.load());
}

void CarvingEngine::scanRange(qint64 start, qint64 end,
                               const CarvingCallback& cb,
                               std::atomic<qint64>& totalScanned,
                               qint64 totalBytes)
{
    const auto& sigs = SignatureDatabase::instance().signatures();
    QByteArray  overlap;
    qint64      lastProgressEmit = 0;

    for (qint64 pos = start; pos < end && !m_cancelledPtr->load(); ) {
        while (m_pausedPtr->load() && !m_cancelledPtr->load())
            QThread::msleep(50);

        qint64 readSize = qMin(kChunkSize, end - pos);
        QByteArray chunk = m_disk->readBytes(pos, readSize);

        if (chunk.isEmpty()) {
            pos += readSize;
            continue;
        }

        // Prepend overlap to catch signatures spanning chunk boundaries
        QByteArray window = overlap + chunk;
        qint64 windowOffset = pos - static_cast<qint64>(overlap.size());

        processChunk(window, windowOffset, sigs, cb);

        overlap = chunk.right(kOverlapSize);
        qint64 advanced = chunk.size();
        pos += advanced;

        // Throttle progress signals — emit every 64 MB scanned by this thread
        totalScanned.fetch_add(advanced, std::memory_order_relaxed);
        qint64 scanned = totalScanned.load(std::memory_order_relaxed);
        if (scanned - lastProgressEmit >= 64LL * 1024 * 1024) {
            lastProgressEmit = scanned;
            int pct = totalBytes > 0
                ? static_cast<int>(scanned * 100 / totalBytes)
                : 0;
            emit progress(scanned, totalBytes);
            Q_UNUSED(pct)
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// processChunk — the hot path
//
// For each byte i in the window:
//   1. Look up m_byFirstByte[window[i]] — O(1), usually 0-1 entries
//   2. For each matching signature, use memcmp to verify the full header
//   3. If matched, search for footer with memchr + memcmp
//   4. Emit carved file
//
// No heap allocations in the inner loop.
// ─────────────────────────────────────────────────────────────────────────────

void CarvingEngine::processChunk(const QByteArray& chunk,
                                  qint64 chunkOffset,
                                  const QVector<FileSignature>& sigs,
                                  const CarvingCallback& cb)
{
    const int    chunkSize = chunk.size();
    const char*  data      = chunk.constData();
    const qint64 diskSize  = m_disk->deviceSize();

    for (int i = 0; i < chunkSize && !m_cancelledPtr->load(); i++) {
        const unsigned char b = static_cast<unsigned char>(data[i]);

        // Fast dispatch: only check signatures that start with this byte
        const auto& candidates = m_byFirstByte[b];
        if (candidates.empty()) continue;

        for (int sigIdx : candidates) {
            const FileSignature& sig = sigs[sigIdx];
            const int hdrOffset = sig.headerOffset;
            const int hdrSize   = sig.header.size();

            // The header starts at (i - hdrOffset) in the chunk
            int checkPos = i - hdrOffset;
            if (checkPos < 0 || checkPos + hdrSize > chunkSize) continue;

            // Zero-allocation header comparison
            if (std::memcmp(data + checkPos,
                            sig.header.constData(),
                            static_cast<size_t>(hdrSize)) != 0)
                continue;

            // Optional deep validator (e.g. WebP RIFF+WEBP check)
            if (sig.validator) {
                int valLen = qMin(64, chunkSize - checkPos);
                QByteArray hdrData(data + checkPos, valLen);  // one alloc per match, rare
                if (!sig.validator(hdrData)) continue;
            }

            qint64 fileStart   = chunkOffset + checkPos;
            qint64 fileEnd     = fileStart;
            bool   foundFooter = false;
            const qint64 maxSize = sig.maxSize > 0 ? sig.maxSize : 50LL * 1024 * 1024;

            if (sig.hasFooter()) {
                const char*  ftr     = sig.footer.constData();
                const int    ftrSize = sig.footer.size();
                int searchStart = checkPos + hdrSize;
                int searchEnd   = qMin(chunkSize - ftrSize,
                                       static_cast<int>(checkPos + maxSize));

                // Search footer within current chunk using memchr + memcmp
                for (int j = searchStart; j <= searchEnd; ) {
                    const void* hit = std::memchr(data + j, ftr[0],
                                                   static_cast<size_t>(searchEnd - j + 1));
                    if (!hit) break;

                    int hitPos = static_cast<int>(
                        static_cast<const char*>(hit) - data);

                    if (hitPos + ftrSize <= chunkSize &&
                        std::memcmp(hit, ftr, static_cast<size_t>(ftrSize)) == 0) {
                        fileEnd     = chunkOffset + hitPos + ftrSize - 1;
                        foundFooter = true;
                        break;
                    }
                    j = hitPos + 1;
                }

                if (!foundFooter) {
                    // Footer not in this chunk — search ahead in disk in 512KB windows
                    // This fixes JPEG truncation when FF D9 spans chunk boundaries
                    constexpr qint64 lookAheadChunk = 512LL * 1024;
                    qint64 searchPos = chunkOffset + chunkSize;
                    qint64 searchLimit = fileStart + maxSize;

                    while (!foundFooter && searchPos < searchLimit
                           && !m_cancelledPtr->load()) {
                        qint64 readLen = qMin(lookAheadChunk, searchLimit - searchPos);
                        QByteArray ahead = m_disk->readBytes(searchPos, readLen);
                        if (ahead.isEmpty()) break;

                        const char* aData = ahead.constData();
                        int aSize = ahead.size();

                        for (int j = 0; j <= aSize - ftrSize; ) {
                            const void* hit = std::memchr(aData + j, ftr[0],
                                                           static_cast<size_t>(aSize - ftrSize - j + 1));
                            if (!hit) break;
                            int hitPos = static_cast<int>(
                                static_cast<const char*>(hit) - aData);
                            if (std::memcmp(hit, ftr, static_cast<size_t>(ftrSize)) == 0) {
                                fileEnd     = searchPos + hitPos + ftrSize - 1;
                                foundFooter = true;
                                break;
                            }
                            j = hitPos + 1;
                        }
                        searchPos += ahead.size();
                    }

                    if (!foundFooter)
                        fileEnd = fileStart + maxSize - 1;
                }
            } else {
                fileEnd = fileStart + maxSize - 1;
            }

            // Clamp to disk boundary
            if (diskSize > 0)
                fileEnd = qMin(fileEnd, diskSize - 1);

            CarvedFile carved;
            carved.extension     = sig.extension;
            carved.mimeType      = sig.mimeType;
            carved.signatureName = sig.name;
            carved.startOffset   = fileStart;
            carved.endOffset     = fileEnd;
            carved.size          = fileEnd - fileStart + 1;
            carved.hasFooter     = foundFooter;
            carved.confidence    = foundFooter ? 0.95 : 0.60;

            cb(carved);

            // Skip past this file — avoid re-detecting the same data
            if (foundFooter) {
                int skipTo = static_cast<int>(fileEnd - chunkOffset);
                if (skipTo > i) i = skipTo;
            }

            break;  // One match per position is enough
        }
    }
}
