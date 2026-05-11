#pragma once

#include <QByteArray>
#include <QMutex>
#include <QMap>
#include <memory>

// ─────────────────────────────────────────────────────────────────────────────
// SectorBuffer — LRU sector cache to avoid redundant disk reads
//
// The EXT4 parser and carving engine both need to re-read the same sectors
// (superblock, group descriptors, inode tables). This cache prevents
// hammering the disk with duplicate reads.
//
// Design:
//   - Fixed capacity (default 256 sectors = 1 MB at 4K sectors)
//   - LRU eviction via access-order tracking
//   - Thread-safe via QMutex
//   - Key = sector number (qint64)
// ─────────────────────────────────────────────────────────────────────────────

class SectorBuffer
{
public:
    explicit SectorBuffer(int capacitySectors = 256);

    // Returns cached sector data, or empty if not cached
    QByteArray get(qint64 sectorNumber) const;

    // Insert sector data into cache
    void put(qint64 sectorNumber, const QByteArray& data);

    // Invalidate entire cache (e.g. when switching devices)
    void clear();

    int  size()     const;
    int  capacity() const { return m_capacity; }
    int  hits()     const { return m_hits; }
    int  misses()   const { return m_misses; }

private:
    void evictLRU();

    mutable QMutex          m_mutex;
    int                     m_capacity;
    QMap<qint64, QByteArray> m_cache;
    QList<qint64>           m_lruOrder;   // front = most recent
    mutable int             m_hits{0};
    mutable int             m_misses{0};
};
