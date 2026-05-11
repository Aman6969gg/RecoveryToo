#pragma once
#include <QAbstractTableModel>
#include <QVector>
#include "../core/DriveInfo.h"

class PartitionTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    explicit PartitionTableModel(QObject* parent = nullptr);
    int      rowCount   (const QModelIndex& parent = {}) const override;
    int      columnCount(const QModelIndex& parent = {}) const override;
    QVariant data       (const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData (int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    void setPartitions(const QList<PartitionInfo>& parts);
    const PartitionInfo& partition(int row) const { return m_parts[row]; }
private:
    QVector<PartitionInfo> m_parts;
};
