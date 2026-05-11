#pragma once

#include <QByteArray>
#include <QString>
#include <cstdint>

// ─────────────────────────────────────────────────────────────────────────────
// IDiskReader — pure interface for raw disk I/O
//
// All implementations MUST be read-only. No write methods exist.
// This interface allows unit testing with mock readers and future
// support for disk images (.img, .dd, .E01).
// ─────────────────────────────────────────────────────────────────────────────

class IDiskReader
{
public:
    virtual ~IDiskReader() = default;

    // Open the device. Returns true on success.
    virtual bool open(const QString& devicePath) = 0;

    // Close and release the file descriptor.
    virtual void close() = 0;

    // Read exactly `size` bytes starting at byte offset `offset`.
    // Returns the data read; empty on error.
    virtual QByteArray read(qint64 offset, qint64 size) = 0;

    // Read a single sector (sectorSize bytes) at logical sector number.
    virtual QByteArray readSector(qint64 sectorNumber) = 0;

    // Read multiple contiguous sectors.
    virtual QByteArray readSectors(qint64 startSector, qint64 count) = 0;

    // Device properties
    virtual qint64  deviceSize()   const = 0;  // total bytes
    virtual quint32 sectorSize()   const = 0;  // bytes per sector
    virtual qint64  sectorCount()  const = 0;  // total sectors
    virtual bool    isOpen()       const = 0;
    virtual QString devicePath()   const = 0;
    virtual QString lastError()    const = 0;
};
