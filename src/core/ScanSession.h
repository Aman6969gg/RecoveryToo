#pragma once

#include <QString>
#include <QDateTime>
#include <QUuid>
#include <QStringList>
#include "DriveInfo.h"

// ─────────────────────────────────────────────────────────────────────────────
// ScanSession — immutable record of a single scan run
//
// Created when the user starts a scan, serialised to JSON for export.
// ─────────────────────────────────────────────────────────────────────────────

enum class ScanType {
    QuickScan,      // EXT4 inode table only
    DeepScan,       // full carving pass
    FullScan        // EXT4 + carving combined
};

enum class ScanStatus {
    Idle,
    Running,
    Paused,
    Completed,
    Cancelled,
    Error
};

struct ScanSession {
    QUuid       sessionId{QUuid::createUuid()};
    QDateTime   startTime{QDateTime::currentDateTime()};
    QDateTime   endTime;
    DriveInfo   targetDrive;
    QString     targetPartition;    // specific partition, empty = whole disk
    ScanType    scanType{ScanType::FullScan};
    ScanStatus  status{ScanStatus::Idle};

    quint64     bytesScanned{0};
    quint64     totalBytes{0};
    int         filesFound{0};
    int         filesRecovered{0};

    QString     outputDirectory;
    QString     sessionNotes;
    QStringList targetExtensions;  // empty = recover all types; e.g. {"jpg","pdf","docx"}

    // Computed
    double progressPercent() const {
        if (totalBytes == 0) return 0.0;
        return (static_cast<double>(bytesScanned) / totalBytes) * 100.0;
    }

    QString statusString() const;
    QString toJson() const;
};
