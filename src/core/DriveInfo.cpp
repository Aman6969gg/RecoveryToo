#include "DriveInfo.h"

QString DriveInfo::sizeHuman() const
{
    constexpr quint64 GB = 1024ULL * 1024 * 1024;
    constexpr quint64 MB = 1024ULL * 1024;
    constexpr quint64 KB = 1024ULL;

    if (sizeBytes >= GB)
        return QString("%1 GB").arg(sizeBytes / GB);
    if (sizeBytes >= MB)
        return QString("%1 MB").arg(sizeBytes / MB);
    if (sizeBytes >= KB)
        return QString("%1 KB").arg(sizeBytes / KB);
    return QString("%1 B").arg(sizeBytes);
}

QString DriveInfo::typeString() const
{
    switch (type) {
    case DriveType::HDD:    return "HDD";
    case DriveType::SSD:    return "SSD";
    case DriveType::NVMe:   return "NVMe";
    case DriveType::USB:    return "USB";
    case DriveType::Loop:   return "Loop";
    case DriveType::Mapper: return "Mapper";
    default:                return "Unknown";
    }
}
