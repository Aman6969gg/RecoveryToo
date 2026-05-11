#include "DeviceSelectionPage.h"
#include "../utils/FormatUtils.h"
#include "../core/Logger.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QGroupBox>
#include <QHeaderView>
#include <QtConcurrent>
#include <QMessageBox>

DeviceSelectionPage::DeviceSelectionPage(DiskManager* disk, QWidget* parent)
    : QWidget(parent)
    , m_disk(disk)
    , m_enumerator(new DeviceEnumerator(this))
    , m_driveModel(new DriveListModel(this))
    , m_partModel(new PartitionTableModel(this))
{
    setupUi();
    refreshDevices();
}

void DeviceSelectionPage::setupUi()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    // Header
    QLabel* title = new QLabel("💾  Device Selection", this);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #58A6FF;");
    layout->addWidget(title);

    // Refresh button
    QPushButton* refreshBtn = new QPushButton("🔄  Refresh Devices", this);
    refreshBtn->setFixedWidth(180);
    connect(refreshBtn, &QPushButton::clicked, this, &DeviceSelectionPage::refreshDevices);
    layout->addWidget(refreshBtn);

    // Splitter: drive list | partition table
    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);

    // Drive list — wider to show model + size
    QGroupBox* driveGroup = new QGroupBox("Physical Drives", splitter);
    QVBoxLayout* dgl = new QVBoxLayout(driveGroup);
    m_driveList = new QListView(driveGroup);
    m_driveList->setModel(m_driveModel);
    m_driveList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_driveList->setWordWrap(true);
    m_driveList->setUniformItemSizes(false);
    dgl->addWidget(m_driveList);
    splitter->addWidget(driveGroup);

    // Right panel: partitions + details
    QWidget* rightPanel = new QWidget(splitter);
    QVBoxLayout* rl = new QVBoxLayout(rightPanel);
    rl->setContentsMargins(0, 0, 0, 0);

    QGroupBox* partGroup = new QGroupBox("Partitions", rightPanel);
    QVBoxLayout* pgl = new QVBoxLayout(partGroup);
    m_partTable = new QTableView(partGroup);
    m_partTable->setModel(m_partModel);
    m_partTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_partTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_partTable->setAlternatingRowColors(true);
    pgl->addWidget(m_partTable);
    rl->addWidget(partGroup);

    // Detail label
    m_detailLabel = new QLabel("Select a drive to see details.", rightPanel);
    m_detailLabel->setStyleSheet(
        "background-color: #161B22;"
        "border: 1px solid #30363D;"
        "border-radius: 6px;"
        "padding: 12px;"
        "color: #8B949E;"
        "font-size: 12px;");
    m_detailLabel->setWordWrap(true);
    m_detailLabel->setMinimumHeight(100);
    rl->addWidget(m_detailLabel);

    splitter->addWidget(rightPanel);
    splitter->setSizes({420, 580});   // give drive list more room
    layout->addWidget(splitter, 1);

    // Select button
    m_selectBtn = new QPushButton("✅  Select This Device for Recovery", this);
    m_selectBtn->setObjectName("btnPrimary");
    m_selectBtn->setEnabled(false);
    m_selectBtn->setFixedHeight(40);
    connect(m_selectBtn, &QPushButton::clicked,
            this, &DeviceSelectionPage::onSelectClicked);
    layout->addWidget(m_selectBtn);

    // Connections
    connect(m_driveList->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &DeviceSelectionPage::onDriveSelected);
    connect(m_partTable->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &DeviceSelectionPage::onPartitionSelected);
}

void DeviceSelectionPage::refreshDevices()
{
    // Store the future to suppress nodiscard warning — we don't need to wait on it
    auto future = QtConcurrent::run([this]() {
        QList<DriveInfo> drives = m_enumerator->enumerateDrives();
        QMetaObject::invokeMethod(this, [this, drives]() {
            m_driveModel->setDrives(drives);
            LOG_INFO_CAT("UI", QString("Device list refreshed: %1 drives").arg(drives.size()));
        }, Qt::QueuedConnection);
    });
    Q_UNUSED(future)
}

void DeviceSelectionPage::onDriveSelected(const QModelIndex& index)
{
    if (!index.isValid()) return;
    const DriveInfo& drive = m_driveModel->drive(index.row());
    m_partModel->setPartitions(drive.partitions);
    updateDriveDetails(drive);
    m_selectedDevice = drive.devicePath;
    m_selectBtn->setEnabled(true);
}

void DeviceSelectionPage::onPartitionSelected(const QModelIndex& index)
{
    if (!index.isValid()) return;
    const PartitionInfo& part = m_partModel->partition(index.row());
    m_selectedDevice = part.devicePath;
    m_selectBtn->setEnabled(true);
}

void DeviceSelectionPage::updateDriveDetails(const DriveInfo& drive)
{
    QString details = QString(
        "<b>Device:</b> %1<br>"
        "<b>Model:</b> %2<br>"
        "<b>Type:</b> %3<br>"
        "<b>Size:</b> %4<br>"
        "<b>Sector Size:</b> %5 bytes<br>"
        "<b>Sectors:</b> %6<br>"
        "<b>Removable:</b> %7<br>"
        "<b>Read-Only:</b> %8")
        .arg(drive.devicePath, drive.model, drive.typeString(),
             drive.sizeHuman())
        .arg(drive.sectorSize)
        .arg(drive.sectorCount)
        .arg(drive.isRemovable ? "Yes" : "No")
        .arg(drive.isReadOnly  ? "Yes" : "No");

    m_detailLabel->setText(details);
    m_detailLabel->setStyleSheet(
        "background-color: #161B22;"
        "border: 1px solid #30363D;"
        "border-radius: 6px;"
        "padding: 12px;"
        "color: #E6EDF3;"
        "font-size: 12px;");
}

void DeviceSelectionPage::onSelectClicked()
{
    if (m_selectedDevice.isEmpty()) return;

    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Confirm Device Selection",
        QString("Open <b>%1</b> for recovery scanning?<br><br>"
                "This device will be opened in <b>read-only</b> mode.<br>"
                "No data will be written to the source disk.")
            .arg(m_selectedDevice),
        QMessageBox::Yes | QMessageBox::No);

    if (reply != QMessageBox::Yes) return;

    if (m_disk->openDevice(m_selectedDevice)) {
        LOG_INFO_CAT("UI", QString("Device selected: %1").arg(m_selectedDevice));
        emit deviceSelected(m_selectedDevice);
    } else {
        QMessageBox::critical(this, "Error",
            QString("Failed to open %1.\n\nMake sure you have root privileges.")
                .arg(m_selectedDevice));
    }
}
