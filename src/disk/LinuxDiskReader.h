#pragma once

#include "IDiskReader.h"
#include <QString>
#include <QMutex>
#include <atomic>

// ─────────────────────────────────────────────────────────────────────────────
// LinuxDiskReader — production IDiskReader using POSIX low-level I/O
//
// Linux internals:
//   open()  — O_RDONLY | O_NONBLOCK (never blocks on removable media)
//   pread() — atomic positioned read, thread-safe without lseek+read race
//   ioctl(BLKGETSIZE64) — total device size in bytes
//   ioctl(BLKSSZGET)    — logical sector size
//   ioctl(BLKPBSZGET)   — physical sector size (4K AF drives)
//
// O_DIRECT mode (optional):
//   Bypasses the page cache for forensic accuracy.
//   Requires 512-byte aligned buffers and offsets.
//   We use posix_memalign() for aligned allocation.
//
// Thread safety:
//   pread() is inherently thread-safe (no shared file position).
//   Multiple worker threads can call read() concurrently on the same fd.
// ─────────────────────────────────────────────────────────────────────────────

class LinuxDiskReader : public IDiskReader
{
public:
    explicit LinuxDiskReader(bool useDirectIO = false);
    ~LinuxDiskReader() override;

    bool       open       (const QString& devicePath) override;
    void       close      ()                          override;
    QByteArray read       (qint64 offset, qint64 size) override;
    QByteArray readSector (qint64 sectorNumber)        override;
    QByteArray readSectors(qint64 startSector, qint64 count) override;

    qint64  deviceSize()  const override { return m_deviceSize; }
    quint32 sectorSize()  const override { return m_sectorSize; }
    qint64  sectorCount() const override { return m_sectorCount; }
    bool    isOpen()      const override { return m_fd >= 0; }
    QString devicePath()  const override { return m_devicePath; }
    QString lastError()   const override { return m_lastError; }

private:
    QByteArray readAligned(qint64 offset, qint64 size);
    void       queryDeviceGeometry();

    int         m_fd{-1};
    bool        m_useDirectIO{false};
    QString     m_devicePath;
    mutable QString m_lastError;

    qint64      m_deviceSize{0};
    quint32     m_sectorSize{512};
    quint32     m_physSectorSize{512};
    qint64      m_sectorCount{0};

    // Alignment requirement for O_DIRECT (must be multiple of physical sector size)
    quint32     m_alignment{512};
};
