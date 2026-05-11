#pragma once

#include <QObject>
#include <memory>
#include "IDiskReader.h"
#include "LinuxDiskReader.h"
#include "SectorBuffer.h"

// ─────────────────────────────────────────────────────────────────────────────
// DiskManager — owns the disk reader and sector cache
//
// Single point of access for all disk I/O in the application.
// Wraps LinuxDiskReader with the SectorBuffer cache.
// ─────────────────────────────────────────────────────────────────────────────

class DiskManager : public QObject
{
    Q_OBJECT

public:
    explicit DiskManager(QObject* parent = nullptr);
    ~DiskManager() override;

    bool openDevice(const QString& devicePath, bool useDirectIO = false);
    void closeDevice();

    // Cached sector read — checks SectorBuffer first
    QByteArray readSector (qint64 sectorNumber);
    QByteArray readSectors(qint64 startSector, qint64 count);
    QByteArray readBytes  (qint64 offset, qint64 size);

    bool    isOpen()      const;
    qint64  deviceSize()  const;
    quint32 sectorSize()  const;
    qint64  sectorCount() const;
    QString devicePath()  const;

    // Cache statistics
    int cacheHits()   const { return m_cache.hits(); }
    int cacheMisses() const { return m_cache.misses(); }
    void clearCache()       { m_cache.clear(); }

signals:
    void deviceOpened (const QString& path);
    void deviceClosed ();
    void readError    (const QString& message);

private:
    std::unique_ptr<LinuxDiskReader> m_reader;
    SectorBuffer                     m_cache{512};  // 512-sector LRU cache
};
