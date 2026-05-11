#include "DriveListModel.h"

DriveListModel::DriveListModel(QObject* parent) : QAbstractListModel(parent) {}

int DriveListModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) return 0;
    return m_drives.size();
}

QVariant DriveListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_drives.size()) return {};
    const DriveInfo& d = m_drives[index.row()];

    if (role == Qt::DisplayRole) {
        // Build a rich one-line description
        QString size = d.sizeHuman();
        QString model = d.model.isEmpty() ? "Unknown Model" : d.model;
        return QString("%1  —  %2  [%3]  %4")
            .arg(d.devicePath, model, d.typeString(), size);
    }
    if (role == Qt::UserRole)
        return d.devicePath;
    if (role == Qt::ToolTipRole)
        return QString("Device: %1\nModel: %2\nType: %3\nSize: %4\nSectors: %5\nSector size: %6 B")
            .arg(d.devicePath, d.model, d.typeString(), d.sizeHuman())
            .arg(d.sectorCount)
            .arg(d.sectorSize);
    return {};
}

void DriveListModel::setDrives(const QList<DriveInfo>& drives)
{
    beginResetModel();
    m_drives = QVector<DriveInfo>(drives.begin(), drives.end());
    endResetModel();
}
