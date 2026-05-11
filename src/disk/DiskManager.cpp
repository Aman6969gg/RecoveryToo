#include "DiskManager.h"
#include "Logger.h"

DiskManager::DiskManager(QObject* parent)
    : QObject(parent)
{}

DiskManager::~DiskManager()
{
    closeDevice();
}

bool DiskManager::openDevice(const QString& devicePath, bool useDirectIO)
{
    closeDevice();
    m_reader = std::make_unique<LinuxDiskReader>(useDirectIO);
    if (!m_reader->open(devicePath)) {
        LOG_ERROR_CAT("DISK", QString("DiskManager: failed to open %1").arg(devicePath));
        m_reader.reset();
        return false;
    }
    m_cache.clear();
    emit deviceOpened(devicePath);
    return true;
}

void DiskManager::closeDevice()
{
    if (m_reader) {
        m_reader->close();
        m_reader.reset();
        emit deviceClosed();
    }
}

QByteArray DiskManager::readSector(qint64 sectorNumber)
{
    if (!m_reader) return {};

    // Check cache first
    QByteArray cached = m_cache.get(sectorNumber);
    if (!cached.isEmpty())
        return cached;

    QByteArray data = m_reader->readSector(sectorNumber);
    if (!data.isEmpty())
        m_cache.put(sectorNumber, data);
    return data;
}

QByteArray DiskManager::readSectors(qint64 startSector, qint64 count)
{
    if (!m_reader) return {};
    // For multi-sector reads we bypass the per-sector cache
    // (too large to cache individually; carving engine handles its own buffering)
    return m_reader->readSectors(startSector, count);
}

QByteArray DiskManager::readBytes(qint64 offset, qint64 size)
{
    if (!m_reader) return {};
    return m_reader->read(offset, size);
}

bool    DiskManager::isOpen()      const { return m_reader && m_reader->isOpen(); }
qint64  DiskManager::deviceSize()  const { return m_reader ? m_reader->deviceSize()  : 0; }
quint32 DiskManager::sectorSize()  const { return m_reader ? m_reader->sectorSize()  : 512; }
qint64  DiskManager::sectorCount() const { return m_reader ? m_reader->sectorCount() : 0; }
QString DiskManager::devicePath()  const { return m_reader ? m_reader->devicePath()  : QString(); }
