#pragma once
#include <QWidget>
#include <QTableView>
#include <QListView>
#include <QPushButton>
#include <QLabel>
#include "../disk/DiskManager.h"
#include "../linux/DeviceEnumerator.h"
#include "../models/DriveListModel.h"
#include "../models/PartitionTableModel.h"

class DeviceSelectionPage : public QWidget {
    Q_OBJECT
public:
    explicit DeviceSelectionPage(DiskManager* disk, QWidget* parent = nullptr);
signals:
    void deviceSelected(const QString& devicePath);
private slots:
    void refreshDevices();
    void onDriveSelected(const QModelIndex& index);
    void onPartitionSelected(const QModelIndex& index);
    void onSelectClicked();
private:
    void setupUi();
    void updateDriveDetails(const DriveInfo& drive);

    DiskManager*          m_disk;
    DeviceEnumerator*     m_enumerator;
    DriveListModel*       m_driveModel;
    PartitionTableModel*  m_partModel;
    QListView*            m_driveList;
    QTableView*           m_partTable;
    QLabel*               m_detailLabel;
    QPushButton*          m_selectBtn;
    QString               m_selectedDevice;
};
