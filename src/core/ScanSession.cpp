#include "ScanSession.h"
#include <QJsonObject>
#include <QJsonDocument>

QString ScanSession::statusString() const
{
    switch (status) {
    case ScanStatus::Idle:      return "Idle";
    case ScanStatus::Running:   return "Running";
    case ScanStatus::Paused:    return "Paused";
    case ScanStatus::Completed: return "Completed";
    case ScanStatus::Cancelled: return "Cancelled";
    case ScanStatus::Error:     return "Error";
    }
    return "Unknown";
}

QString ScanSession::toJson() const
{
    QJsonObject obj;
    obj["sessionId"]       = sessionId.toString();
    obj["startTime"]       = startTime.toString(Qt::ISODate);
    obj["endTime"]         = endTime.toString(Qt::ISODate);
    obj["targetDevice"]    = targetDrive.devicePath;
    obj["targetPartition"] = targetPartition;
    obj["scanType"]        = static_cast<int>(scanType);
    obj["status"]          = statusString();
    obj["bytesScanned"]    = static_cast<qint64>(bytesScanned);
    obj["totalBytes"]      = static_cast<qint64>(totalBytes);
    obj["filesFound"]      = filesFound;
    obj["filesRecovered"]  = filesRecovered;
    obj["outputDirectory"] = outputDirectory;
    obj["sessionNotes"]    = sessionNotes;

    return QJsonDocument(obj).toJson(QJsonDocument::Indented);
}
