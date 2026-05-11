#include "PartitionTableModel.h"
#include "../utils/FormatUtils.h"

PartitionTableModel::PartitionTableModel(QObject* parent) : QAbstractTableModel(parent) {}

int PartitionTableModel::rowCount(const QModelIndex& p) const { return p.isValid() ? 0 : m_parts.size(); }
int PartitionTableModel::columnCount(const QModelIndex& p) const { return p.isValid() ? 0 : 5; }

QVariant PartitionTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_parts.size()) return {};
    const PartitionInfo& p = m_parts[index.row()];
    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case 0: return p.devicePath;
        case 1: return p.fsType;
        case 2: return FormatUtils::formatSize(static_cast<qint64>(p.sizeBytes));
        case 3: return p.mountPoint.isEmpty() ? "(unmounted)" : p.mountPoint;
        case 4: return p.isMounted ? "Yes" : "No";
        }
    }
    return {};
}

QVariant PartitionTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) return {};
    switch (section) {
    case 0: return "Device";
    case 1: return "Filesystem";
    case 2: return "Size";
    case 3: return "Mount Point";
    case 4: return "Mounted";
    }
    return {};
}

void PartitionTableModel::setPartitions(const QList<PartitionInfo>& parts)
{
    beginResetModel();
    m_parts = QVector<PartitionInfo>(parts.begin(), parts.end());
    endResetModel();
}
