#include "SectorBuffer.h"

SectorBuffer::SectorBuffer(int capacitySectors)
    : m_capacity(capacitySectors)
{}

QByteArray SectorBuffer::get(qint64 sectorNumber) const
{
    QMutexLocker lock(&m_mutex);
    auto it = m_cache.find(sectorNumber);
    if (it == m_cache.end()) {
        ++m_misses;
        return {};
    }
    ++m_hits;
    // Move to front of LRU list (most recently used)
    const_cast<QList<qint64>&>(m_lruOrder).removeOne(sectorNumber);
    const_cast<QList<qint64>&>(m_lruOrder).prepend(sectorNumber);
    return it.value();
}

void SectorBuffer::put(qint64 sectorNumber, const QByteArray& data)
{
    QMutexLocker lock(&m_mutex);
    if (m_cache.contains(sectorNumber)) {
        m_lruOrder.removeOne(sectorNumber);
    } else if (m_cache.size() >= m_capacity) {
        evictLRU();
    }
    m_cache[sectorNumber] = data;
    m_lruOrder.prepend(sectorNumber);
}

void SectorBuffer::evictLRU()
{
    if (m_lruOrder.isEmpty()) return;
    qint64 oldest = m_lruOrder.takeLast();
    m_cache.remove(oldest);
}

void SectorBuffer::clear()
{
    QMutexLocker lock(&m_mutex);
    m_cache.clear();
    m_lruOrder.clear();
    m_hits   = 0;
    m_misses = 0;
}

int SectorBuffer::size() const
{
    QMutexLocker lock(&m_mutex);
    return m_cache.size();
}
