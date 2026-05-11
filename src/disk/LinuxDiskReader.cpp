#include "LinuxDiskReader.h"
#include "Logger.h"

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/fs.h>
#include <cerrno>
#include <cstring>
#include <cstdlib>   // posix_memalign

// ─────────────────────────────────────────────────────────────────────────────
// LinuxDiskReader implementation
// ─────────────────────────────────────────────────────────────────────────────

LinuxDiskReader::LinuxDiskReader(bool useDirectIO)
    : m_useDirectIO(useDirectIO)
{}

LinuxDiskReader::~LinuxDiskReader()
{
    close();
}

bool LinuxDiskReader::open(const QString& devicePath)
{
    if (m_fd >= 0)
        close();

    m_devicePath = devicePath;

    // Build open flags
    // O_RDONLY  — read-only, never write
    // O_NONBLOCK — don't block waiting for removable media
    // O_DIRECT  — bypass page cache (optional, forensic mode)
    int flags = O_RDONLY | O_NONBLOCK;
    if (m_useDirectIO)
        flags |= O_DIRECT;

    m_fd = ::open(devicePath.toLocal8Bit().constData(), flags);
    if (m_fd < 0) {
        m_lastError = QString("open(%1) failed: %2")
                          .arg(devicePath, strerror(errno));
        LOG_ERROR_CAT("DISK", m_lastError);
        return false;
    }

    queryDeviceGeometry();

    LOG_INFO_CAT("DISK", QString("Opened %1 — size=%2 bytes, sector=%3 B, sectors=%4")
                     .arg(devicePath)
                     .arg(m_deviceSize)
                     .arg(m_sectorSize)
                     .arg(m_sectorCount));
    return true;
}

void LinuxDiskReader::close()
{
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
        LOG_INFO_CAT("DISK", QString("Closed %1").arg(m_devicePath));
    }
}

void LinuxDiskReader::queryDeviceGeometry()
{
    // Total size in bytes
    if (::ioctl(m_fd, BLKGETSIZE64, &m_deviceSize) != 0) {
        LOG_WARN_CAT("DISK", "BLKGETSIZE64 failed, size unknown");
        m_deviceSize = 0;
    }

    // Logical sector size (typically 512)
    unsigned int lss = 512;
    if (::ioctl(m_fd, BLKSSZGET, &lss) == 0)
        m_sectorSize = lss;

    // Physical sector size (4096 for Advanced Format drives)
    unsigned int pss = 512;
    if (::ioctl(m_fd, BLKPBSZGET, &pss) == 0)
        m_physSectorSize = pss;

    // Alignment for O_DIRECT must be a multiple of physical sector size
    m_alignment = m_physSectorSize;

    if (m_sectorSize > 0)
        m_sectorCount = m_deviceSize / m_sectorSize;
}

// ─────────────────────────────────────────────────────────────────────────────
// read() — the core I/O primitive
//
// Uses pread() which is:
//   - Atomic: no lseek+read race condition
//   - Thread-safe: multiple threads can call pread() on the same fd
//   - Positioned: doesn't change the file offset
//
// For O_DIRECT, we must:
//   1. Align the offset down to a sector boundary
//   2. Allocate an aligned buffer (posix_memalign)
//   3. Read the aligned region
//   4. Extract the requested sub-range
// ─────────────────────────────────────────────────────────────────────────────

QByteArray LinuxDiskReader::read(qint64 offset, qint64 size)
{
    if (m_fd < 0) {
        m_lastError = "Device not open";
        return {};
    }
    if (offset < 0 || size <= 0) {
        m_lastError = "Invalid offset or size";
        return {};
    }
    if (m_deviceSize > 0 && offset >= m_deviceSize) {
        return {};  // Past end of device
    }

    // Clamp to device boundary
    if (m_deviceSize > 0 && offset + size > m_deviceSize)
        size = m_deviceSize - offset;

    if (m_useDirectIO)
        return readAligned(offset, size);

    // Standard buffered read via pread()
    QByteArray buf(static_cast<int>(size), '\0');
    qint64 totalRead = 0;

    while (totalRead < size) {
        ssize_t n = ::pread(m_fd,
                            buf.data() + totalRead,
                            static_cast<size_t>(size - totalRead),
                            offset + totalRead);
        if (n < 0) {
            if (errno == EINTR) continue;  // interrupted, retry
            m_lastError = QString("pread failed at offset %1: %2")
                              .arg(offset + totalRead)
                              .arg(strerror(errno));
            LOG_WARN_CAT("DISK", m_lastError);
            buf.resize(static_cast<int>(totalRead));
            break;
        }
        if (n == 0) break;  // EOF
        totalRead += n;
    }

    buf.resize(static_cast<int>(totalRead));
    return buf;
}

// ─────────────────────────────────────────────────────────────────────────────
// readAligned() — O_DIRECT aligned read
//
// O_DIRECT requires:
//   - offset aligned to physical sector size
//   - buffer address aligned to physical sector size
//   - transfer size aligned to physical sector size
// ─────────────────────────────────────────────────────────────────────────────

QByteArray LinuxDiskReader::readAligned(qint64 offset, qint64 size)
{
    const qint64 align     = static_cast<qint64>(m_alignment);
    const qint64 alignedOff = (offset / align) * align;
    const qint64 prefix     = offset - alignedOff;
    const qint64 alignedSz  = ((prefix + size + align - 1) / align) * align;

    // Allocate aligned buffer
    void* rawBuf = nullptr;
    if (::posix_memalign(&rawBuf, m_alignment, static_cast<size_t>(alignedSz)) != 0) {
        m_lastError = "posix_memalign failed";
        return {};
    }

    ssize_t n = ::pread(m_fd, rawBuf, static_cast<size_t>(alignedSz), alignedOff);
    if (n < 0) {
        m_lastError = QString("pread(O_DIRECT) failed: %1").arg(strerror(errno));
        ::free(rawBuf);
        return {};
    }

    // Extract the requested sub-range
    QByteArray result(static_cast<const char*>(rawBuf) + prefix,
                      static_cast<int>(qMin(size, n - prefix)));
    ::free(rawBuf);
    return result;
}

QByteArray LinuxDiskReader::readSector(qint64 sectorNumber)
{
    return read(sectorNumber * m_sectorSize, m_sectorSize);
}

QByteArray LinuxDiskReader::readSectors(qint64 startSector, qint64 count)
{
    return read(startSector * m_sectorSize,
                count       * m_sectorSize);
}
