#pragma once

#include <QString>
#include <QStringList>

// ─────────────────────────────────────────────────────────────────────────────
// DriveInfo — value type describing a physical or logical disk device
//
// Populated by DeviceEnumerator (Phase 2) from /sys/block + /proc/partitions.
// ─────────────────────────────────────────────────────────────────────────────

enum class DriveType {
    Unknown,
    HDD,
    SSD,
    NVMe,
    USB,
    Loop,
    Mapper   // /dev/mapper/* (LVM/LUKS)
};

enum class PartitionScheme {
    Unknown,
    MBR,
    GPT,
    None
};

struct PartitionInfo {
    QString     devicePath;     // e.g. /dev/sda1
    QString     mountPoint;     // e.g. /home  (empty if unmounted)
    QString     fsType;         // ext4, btrfs, vfat, etc.
    quint64     sizeBytes{0};
    quint64     usedBytes{0};
    int         partitionNumber{0};
    bool        isMounted{false};
};

struct DriveInfo {
    QString             devicePath;     // /dev/sda, /dev/nvme0n1
    QString             model;          // from /sys/block/sdX/device/model
    QString             serial;         // from /sys/block/sdX/device/serial
    QString             firmware;
    DriveType           type{DriveType::Unknown};
    PartitionScheme     partitionScheme{PartitionScheme::Unknown};
    quint64             sizeBytes{0};
    quint64             sectorSize{512};
    quint64             sectorCount{0};
    bool                isRemovable{false};
    bool                isReadOnly{false};
    QList<PartitionInfo> partitions;

    // Helpers
    QString sizeHuman() const;
    QString typeString() const;
    bool    isValid()   const { return !devicePath.isEmpty(); }
};
