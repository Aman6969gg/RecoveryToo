#pragma once

#include <QObject>
#include <QList>
#include <QString>
#include "DriveInfo.h"

// ─────────────────────────────────────────────────────────────────────────────
// DeviceEnumerator — discovers all block devices on the Linux system
//
// Linux internals used:
//   /sys/block/          — kernel-exported block device attributes
//   /proc/partitions     — partition table from kernel
//   /sys/block/X/queue/  — rotational flag, scheduler, sector size
//   /sys/block/X/device/ — model, vendor, serial (SCSI/ATA)
//   /sys/block/X/removable — USB/removable flag
//   /proc/mounts         — current mount points
//
// No external tools (lsblk, udevadm) are required — pure kernel interfaces.
// ─────────────────────────────────────────────────────────────────────────────

class DeviceEnumerator : public QObject
{
    Q_OBJECT

public:
    explicit DeviceEnumerator(QObject* parent = nullptr);

    // Synchronous enumeration — call from a worker thread
    QList<DriveInfo> enumerateDrives();

    // Refresh a single drive's partition list
    DriveInfo refreshDrive(const QString& devicePath);

signals:
    void driveAdded  (const DriveInfo& drive);
    void driveRemoved(const QString& devicePath);

private:
    DriveInfo       parseDrive     (const QString& blockName);
    PartitionInfo   parsePartition (const QString& partName, const QString& parentDev);
    DriveType       detectDriveType(const QString& blockName);
    quint64         readSysUInt64  (const QString& path);
    QString         readSysString  (const QString& path);
    QMap<QString, QString> parseMounts();
    QMap<QString, QString> parseFsTypes();
};
