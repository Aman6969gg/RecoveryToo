#pragma once

#include <QObject>
#include <QString>
#include <QMap>

// ─────────────────────────────────────────────────────────────────────────────
// SmartMonitor — reads S.M.A.R.T. health data from ATA/NVMe drives
//
// Uses Linux ioctl(HDIO_DRIVE_CMD) for ATA SMART READ DATA.
// Falls back to parsing /sys/block/X/device/health for NVMe.
//
// SMART attributes relevant to recovery:
//   #5   Reallocated Sectors Count  — bad sectors remapped
//   #187 Reported Uncorrectable     — read errors not corrected
//   #197 Current Pending Sector     — sectors waiting to be remapped
//   #198 Offline Uncorrectable      — sectors that failed offline scan
// ─────────────────────────────────────────────────────────────────────────────

struct SmartAttribute {
    int     id{0};
    QString name;
    quint64 rawValue{0};
    quint8  value{0};      // normalized 0-255
    quint8  threshold{0};
    bool    failed{false};
};

struct SmartData {
    QString             devicePath;
    bool                available{false};
    bool                healthy{true};
    QString             overallStatus;
    QList<SmartAttribute> attributes;
    quint64             powerOnHours{0};
    quint64             powerCycles{0};
    quint64             reallocatedSectors{0};
    quint64             pendingSectors{0};
    quint64             uncorrectableErrors{0};
};

class SmartMonitor : public QObject
{
    Q_OBJECT

public:
    explicit SmartMonitor(QObject* parent = nullptr);

    SmartData readSmartData(const QString& devicePath);

private:
    SmartData readAtaSmart (const QString& devicePath, int fd);
    SmartData readNvmeSmart(const QString& devicePath);
    QString   attributeName(int id) const;
};
