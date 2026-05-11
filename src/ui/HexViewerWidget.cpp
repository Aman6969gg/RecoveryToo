#include "HexViewerWidget.h"
#include "../utils/HexUtils.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>

HexViewerWidget::HexViewerWidget(DiskManager* disk, QWidget* parent)
    : QWidget(parent), m_disk(disk)
{
    setupUi();
}

void HexViewerWidget::setupUi()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    // Navigation bar
    QHBoxLayout* navLayout = new QHBoxLayout();
    QLabel* offsetLabel = new QLabel("Sector:", this);
    m_offsetEdit = new QLineEdit("0", this);
    m_offsetEdit->setFixedWidth(120);
    QPushButton* goBtn   = new QPushButton("Go",   this);
    QPushButton* prevBtn = new QPushButton("◀ Prev", this);
    QPushButton* nextBtn = new QPushButton("Next ▶", this);
    m_infoLabel = new QLabel("", this);
    m_infoLabel->setStyleSheet("color: #8B949E; font-size: 11px;");

    connect(goBtn, &QPushButton::clicked, this, [this]() {
        loadSector(m_offsetEdit->text().toLongLong());
    });
    connect(prevBtn, &QPushButton::clicked, this, [this]() {
        if (m_currentSector > 0) loadSector(m_currentSector - 1);
    });
    connect(nextBtn, &QPushButton::clicked, this, [this]() {
        loadSector(m_currentSector + 1);
    });

    navLayout->addWidget(offsetLabel);
    navLayout->addWidget(m_offsetEdit);
    navLayout->addWidget(goBtn);
    navLayout->addWidget(prevBtn);
    navLayout->addWidget(nextBtn);
    navLayout->addWidget(m_infoLabel, 1);
    layout->addLayout(navLayout);

    m_hexView = new QPlainTextEdit(this);
    m_hexView->setReadOnly(true);
    m_hexView->setStyleSheet(
        "font-family: 'JetBrains Mono', 'Courier New', monospace;"
        "font-size: 12px;"
        "background-color: #0D1117;"
        "color: #E6EDF3;"
        "border: 1px solid #30363D;"
        "border-radius: 6px;");
    layout->addWidget(m_hexView, 1);
}

void HexViewerWidget::setDisk(DiskManager* disk)
{
    m_disk = disk;
    loadSector(0);
}

void HexViewerWidget::goToOffset(qint64 offset)
{
    if (!m_disk || !m_disk->isOpen()) return;
    qint64 sector = offset / m_disk->sectorSize();
    loadSector(sector);
}

void HexViewerWidget::loadSector(qint64 sectorNumber)
{
    if (!m_disk || !m_disk->isOpen()) {
        m_hexView->setPlainText("No disk open.");
        return;
    }

    m_currentSector = sectorNumber;
    m_offsetEdit->setText(QString::number(sectorNumber));

    QByteArray data = m_disk->readSector(sectorNumber);
    if (data.isEmpty()) {
        m_hexView->setPlainText("Failed to read sector.");
        return;
    }

    qint64 byteOffset = sectorNumber * m_disk->sectorSize();
    m_hexView->setPlainText(HexUtils::hexDump(data, byteOffset));
    m_infoLabel->setText(QString("Sector %1  |  Offset 0x%2  |  %3 bytes")
                             .arg(sectorNumber)
                             .arg(byteOffset, 0, 16)
                             .arg(data.size()));
}
