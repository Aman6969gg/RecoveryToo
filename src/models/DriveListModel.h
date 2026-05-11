#pragma once
#include <QAbstractListModel>
#include <QVector>
#include "../core/DriveInfo.h"

class DriveListModel : public QAbstractListModel {
    Q_OBJECT
public:
    explicit DriveListModel(QObject* parent = nullptr);
    int      rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    void setDrives(const QList<DriveInfo>& drives);
    const DriveInfo& drive(int row) const { return m_drives[row]; }
private:
    QVector<DriveInfo> m_drives;
};
