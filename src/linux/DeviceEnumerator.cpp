#include "DeviceEnumerator.h"
#include "Logger.h"

#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QFileInfo>

// Linux headers for ioctl disk geometry
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/fs.h>       // BLKGETSIZE64, BLKSSZGET
#include <linux/hdreg.h>    // HDIO_GET_IDENTITY (ATA)

// ─────────────────────────────────────────────────────────────────────────────
// DeviceEnumerator implementation
//
// Walk /sys/block to find all top-level block devices, then for each one:
//   1. Read model/serial/size from sysfs
//   2. Detect type (HDD/SSD/NVMe/USB) via rotational + subsystem
//   3. Open the device with O_RDONLY to query sector size via ioctl
//   4. Walk child entries (sda1, sda2…) for partitions
//   5. Cross-reference /proc/mounts for mount points
// ─────────────────────────────────────────────────────────────────────────────

DeviceEnumerator::DeviceEnumerator(QObject* parent)
    : QObject(parent)
{}

QList<DriveInfo> DeviceEnumerator::enumerateDrives()
{
    QList<DriveInfo> drives;

    QDir sysBlock("/sys/block");
    const QStringList entries = sysBlock.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QString& name : entries) {
        // Skip loop devices unless they have a backing file (optional)
        // We include them for completeness
        DriveInfo info = parseDrive(name);
        if (info.isValid()) {
            drives.append(info);
            LOG_INFO_CAT("ENUM", QString("Found device: %1 (%2, %3)")
                             .arg(info.devicePath, info.typeString(), info.sizeHuman()));
        }
    }

    return drives;
}

DriveInfo DeviceEnumerator::parseDrive(const QString& blockName)
{
    DriveInfo info;
    const QString sysPath = "/sys/block/" + blockName;

    info.devicePath = "/dev/" + blockName;

    // ── Model / Serial ────────────────────────────────────────────────────────
    info.model    = readSysString(sysPath + "/device/model").trimmed();
    info.serial   = readSysString(sysPath + "/device/serial").trimmed();
    info.firmware = readSysString(sysPath + "/device/firmware_rev").trimmed();

    // ── Removable flag ────────────────────────────────────────────────────────
    info.isRemovable = (readSysUInt64(sysPath + "/removable") == 1);

    // ── Read-only flag ────────────────────────────────────────────────────────
    info.isReadOnly = (readSysUInt64(sysPath + "/ro") == 1);

    // ── Drive type ────────────────────────────────────────────────────────────
    info.type = detectDriveType(blockName);

    // ── Size and sector info via ioctl ────────────────────────────────────────
    // We open with O_RDONLY | O_NONBLOCK so we don't block on removable media
    int fd = ::open(info.devicePath.toLocal8Bit().constData(),
                    O_RDONLY | O_NONBLOCK);
    if (fd >= 0) {
        // Physical sector size (4096 for AF drives, 512 for legacy)
        unsigned int sectorSize = 512;
        if (::ioctl(fd, BLKSSZGET, &sectorSize) == 0)
            info.sectorSize = sectorSize;

        // Total size in bytes
        quint64 sizeBytes = 0;
        if (::ioctl(fd, BLKGETSIZE64, &sizeBytes) == 0)
            info.sizeBytes = sizeBytes;

        if (info.sectorSize > 0)
            info.sectorCount = info.sizeBytes / info.sectorSize;

        ::close(fd);
    } else {
        // Fallback: read from sysfs (less accurate for some devices)
        quint64 sectors = readSysUInt64(sysPath + "/size");
        info.sectorSize  = 512;
        info.sectorCount = sectors;
        info.sizeBytes   = sectors * 512;
    }

    // ── Partitions ────────────────────────────────────────────────────────────
    QDir blockDir(sysPath);
    const QStringList children = blockDir.entryList(
        QStringList() << (blockName + "*"),
        QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QString& child : children) {
        // child is e.g. "sda1", "nvme0n1p1"
        PartitionInfo part = parsePartition(child, info.devicePath);
        if (!part.devicePath.isEmpty())
            info.partitions.append(part);
    }

    return info;
}

PartitionInfo DeviceEnumerator::parsePartition(const QString& partName,
                                                const QString& parentDev)
{
    Q_UNUSED(parentDev)
    PartitionInfo part;
    part.devicePath = "/dev/" + partName;

    // ── Size via ioctl (most accurate) ────────────────────────────────────────
    // Try opening the partition device directly — same as we do for the drive.
    // This works even without root for size queries on most systems.
    int fd = ::open(part.devicePath.toLocal8Bit().constData(), O_RDONLY | O_NONBLOCK);
    if (fd >= 0) {
        quint64 sizeBytes = 0;
        if (::ioctl(fd, BLKGETSIZE64, &sizeBytes) == 0)
            part.sizeBytes = sizeBytes;
        ::close(fd);
    }

    // ── Fallback: sysfs size (in 512-byte sectors) ────────────────────────────
    // Correct sysfs path for a partition is /sys/block/<disk>/<partition>/size
    // e.g. /sys/block/sda/sda1/size  (NOT /sys/block/sda1/sda1/size)
    if (part.sizeBytes == 0) {
        // Strip trailing digits to get parent disk name (sda1 → sda, nvme0n1p1 → nvme0n1)
        QString parentName = partName;
        // Remove trailing partition number
        while (!parentName.isEmpty() && parentName.back().isDigit())
            parentName.chop(1);
        // Handle nvme "p" suffix: nvme0n1p → nvme0n1
        if (parentName.endsWith('p') && parentName.contains("nvme"))
            parentName.chop(1);

        const QString sysPath = QString("/sys/block/%1/%2/size").arg(parentName, partName);
        quint64 sectors = readSysUInt64(sysPath);
        part.sizeBytes  = sectors * 512;
    }

    // ── Mount point and filesystem type from /proc/mounts ─────────────────────
    auto mounts  = parseMounts();
    auto fsTypes = parseFsTypes();

    if (mounts.contains(part.devicePath)) {
        part.mountPoint = mounts[part.devicePath];
        part.isMounted  = true;
    }
    if (fsTypes.contains(part.devicePath)) {
        part.fsType = fsTypes[part.devicePath];
    }

    return part;
}

DriveType DeviceEnumerator::detectDriveType(const QString& blockName)
{
    const QString sysPath = "/sys/block/" + blockName;

    // NVMe: device name starts with "nvme"
    if (blockName.startsWith("nvme"))
        return DriveType::NVMe;

    // Loop device
    if (blockName.startsWith("loop"))
        return DriveType::Loop;

    // Mapper (LVM/LUKS)
    if (blockName.startsWith("dm-"))
        return DriveType::Mapper;

    // USB: check subsystem symlink
    QFileInfo subsystem(sysPath + "/device/subsystem");
    if (subsystem.exists()) {
        QString target = subsystem.symLinkTarget();
        if (target.contains("usb"))
            return DriveType::USB;
    }

    // Rotational flag: 1 = HDD, 0 = SSD
    quint64 rotational = readSysUInt64(sysPath + "/queue/rotational");
    return (rotational == 1) ? DriveType::HDD : DriveType::SSD;
}

// ─── sysfs helpers ────────────────────────────────────────────────────────────

quint64 DeviceEnumerator::readSysUInt64(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return 0;
    QTextStream ts(&f);
    quint64 val = 0;
    ts >> val;
    return val;
}

QString DeviceEnumerator::readSysString(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QTextStream(&f).readAll().trimmed();
}

// ─── /proc/mounts parser ──────────────────────────────────────────────────────
// Format: device mountpoint fstype options dump pass
// Returns: device → mountpoint map

QMap<QString, QString> DeviceEnumerator::parseMounts()
{
    QMap<QString, QString> result;
    QFile f("/proc/mounts");
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return result;

    QTextStream ts(&f);
    QString line;
    while (ts.readLineInto(&line)) {
        const QStringList parts = line.split(' ', Qt::SkipEmptyParts);
        if (parts.size() >= 2)
            result[parts[0]] = parts[1];
    }
    return result;
}

QMap<QString, QString> DeviceEnumerator::parseFsTypes()
{
    QMap<QString, QString> result;
    QFile f("/proc/mounts");
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return result;

    QTextStream ts(&f);
    QString line;
    while (ts.readLineInto(&line)) {
        const QStringList parts = line.split(' ', Qt::SkipEmptyParts);
        if (parts.size() >= 3)
            result[parts[0]] = parts[2];
    }
    return result;
}

DriveInfo DeviceEnumerator::refreshDrive(const QString& devicePath)
{
    // Strip /dev/ prefix to get block name
    QString blockName = devicePath;
    blockName.remove("/dev/");
    return parseDrive(blockName);
}
