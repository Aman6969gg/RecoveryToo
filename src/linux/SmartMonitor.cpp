#include "SmartMonitor.h"
#include "Logger.h"

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/hdreg.h>

#include <QFile>
#include <QTextStream>
#include <cstring>

// ─────────────────────────────────────────────────────────────────────────────
// ATA SMART command constants
// ─────────────────────────────────────────────────────────────────────────────
static constexpr quint8 ATA_SMART_CMD        = 0xB0;
static constexpr quint8 ATA_SMART_READ_DATA  = 0xD0;
static constexpr quint8 ATA_SMART_RETURN_STATUS = 0xDA;
static constexpr int    SMART_DATA_SIZE      = 512;

SmartMonitor::SmartMonitor(QObject* parent)
    : QObject(parent)
{}

SmartData SmartMonitor::readSmartData(const QString& devicePath)
{
    SmartData data;
    data.devicePath = devicePath;

    // NVMe devices use a different interface
    if (devicePath.contains("nvme")) {
        return readNvmeSmart(devicePath);
    }

    int fd = ::open(devicePath.toLocal8Bit().constData(),
                    O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        LOG_WARN_CAT("SMART", QString("Cannot open %1 for SMART read").arg(devicePath));
        return data;
    }

    data = readAtaSmart(devicePath, fd);
    ::close(fd);
    return data;
}

SmartData SmartMonitor::readAtaSmart(const QString& devicePath, int fd)
{
    SmartData data;
    data.devicePath = devicePath;

    // ATA SMART READ DATA command via HDIO_DRIVE_CMD ioctl
    // Buffer layout: [cmd, nsect, feature, 0, data...]
    unsigned char buf[4 + SMART_DATA_SIZE] = {};
    buf[0] = ATA_SMART_CMD;
    buf[1] = 1;                     // sector count
    buf[2] = ATA_SMART_READ_DATA;   // feature
    buf[3] = 0;

    if (::ioctl(fd, HDIO_DRIVE_CMD, buf) != 0) {
        LOG_WARN_CAT("SMART", QString("HDIO_DRIVE_CMD failed for %1").arg(devicePath));
        data.available = false;
        return data;
    }

    data.available = true;

    // SMART data starts at buf[4]
    // Each attribute is 12 bytes, starting at offset 2, up to 30 attributes
    const unsigned char* smartData = buf + 4;

    for (int i = 0; i < 30; i++) {
        const unsigned char* attr = smartData + 2 + (i * 12);
        quint8 id = attr[0];
        if (id == 0) continue;

        SmartAttribute a;
        a.id        = id;
        a.name      = attributeName(id);
        a.value     = attr[3];
        a.threshold = 0; // threshold requires separate SMART READ THRESHOLDS command
        // Raw value is 6 bytes little-endian at offset 5
        a.rawValue  = 0;
        for (int b = 0; b < 6; b++)
            a.rawValue |= (static_cast<quint64>(attr[5 + b]) << (8 * b));

        // Extract well-known attributes
        switch (id) {
        case 9:   data.powerOnHours        = a.rawValue & 0xFFFF; break;
        case 12:  data.powerCycles         = a.rawValue & 0xFFFF; break;
        case 5:   data.reallocatedSectors  = a.rawValue & 0xFFFF; break;
        case 197: data.pendingSectors      = a.rawValue & 0xFFFF; break;
        case 198: data.uncorrectableErrors = a.rawValue & 0xFFFF; break;
        default:  break;
        }

        data.attributes.append(a);
    }

    // Overall health: check SMART RETURN STATUS
    unsigned char statusBuf[4] = {};
    statusBuf[0] = ATA_SMART_CMD;
    statusBuf[1] = 0;
    statusBuf[2] = ATA_SMART_RETURN_STATUS;
    statusBuf[3] = 0;

    if (::ioctl(fd, HDIO_DRIVE_CMD, statusBuf) == 0) {
        // If cylinder high/low == 0x2C/0xF4, drive is failing
        data.healthy = !(statusBuf[2] == 0x2C && statusBuf[3] == 0xF4);
    }

    data.overallStatus = data.healthy ? "PASSED" : "FAILED";

    LOG_INFO_CAT("SMART", QString("%1: %2, Reallocated=%3, Pending=%4")
                     .arg(devicePath, data.overallStatus)
                     .arg(data.reallocatedSectors)
                     .arg(data.pendingSectors));

    return data;
}

SmartData SmartMonitor::readNvmeSmart(const QString& devicePath)
{
    SmartData data;
    data.devicePath = devicePath;

    // NVMe health is exposed via /sys/block/nvmeXnY/device/health_status
    // or via nvme-cli, but we use sysfs for zero-dependency approach
    QString blockName = devicePath;
    blockName.remove("/dev/");

    QFile healthFile(QString("/sys/block/%1/device/health_status").arg(blockName));
    if (healthFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString status = QTextStream(&healthFile).readAll().trimmed();
        data.available = true;
        data.healthy   = (status == "0" || status.toLower() == "ok");
        data.overallStatus = data.healthy ? "PASSED" : "WARNING";
    } else {
        data.available = false;
        data.overallStatus = "N/A";
    }

    return data;
}

QString SmartMonitor::attributeName(int id) const
{
    static const QMap<int, QString> names = {
        {1,   "Raw Read Error Rate"},
        {3,   "Spin Up Time"},
        {4,   "Start/Stop Count"},
        {5,   "Reallocated Sectors Count"},
        {7,   "Seek Error Rate"},
        {9,   "Power On Hours"},
        {10,  "Spin Retry Count"},
        {12,  "Power Cycle Count"},
        {187, "Reported Uncorrectable Errors"},
        {188, "Command Timeout"},
        {190, "Airflow Temperature"},
        {194, "Temperature"},
        {196, "Reallocation Event Count"},
        {197, "Current Pending Sector Count"},
        {198, "Offline Uncorrectable Sector Count"},
        {199, "UDMA CRC Error Count"},
        {200, "Multi-Zone Error Rate"},
    };
    return names.value(id, QString("Attribute #%1").arg(id));
}
