#include "SettingsPage.h"
#include "../core/AppConfig.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QThread>

SettingsPage::SettingsPage(QWidget* parent) : QWidget(parent) { setupUi(); }

void SettingsPage::setupUi()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    QLabel* title = new QLabel("🔧  Settings", this);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #58A6FF;");
    layout->addWidget(title);

    AppConfig& cfg = AppConfig::instance();

    // Scan settings
    QGroupBox* scanGroup = new QGroupBox("Scan Settings", this);
    QFormLayout* sf = new QFormLayout(scanGroup);

    auto* chunkSpin = new QSpinBox(scanGroup);
    chunkSpin->setRange(1, 64);
    chunkSpin->setValue(cfg.chunkSizeMB());
    chunkSpin->setSuffix(" MB");
    sf->addRow("Read Chunk Size:", chunkSpin);

    auto* threadSpin = new QSpinBox(scanGroup);
    threadSpin->setRange(1, QThread::idealThreadCount());
    threadSpin->setValue(cfg.threadCount());
    sf->addRow("Worker Threads:", threadSpin);

    auto* directIOCheck = new QCheckBox("Use O_DIRECT (forensic mode)", scanGroup);
    directIOCheck->setChecked(cfg.useDirectIO());
    sf->addRow("", directIOCheck);

    layout->addWidget(scanGroup);

    // Output settings
    QGroupBox* outGroup = new QGroupBox("Output Settings", this);
    QFormLayout* of = new QFormLayout(outGroup);

    auto* outEdit = new QLineEdit(cfg.outputDirectory(), outGroup);
    auto* browseBtn = new QPushButton("Browse...", outGroup);
    QHBoxLayout* outRow = new QHBoxLayout();
    outRow->addWidget(outEdit, 1);
    outRow->addWidget(browseBtn);
    connect(browseBtn, &QPushButton::clicked, this, [outEdit, this]() {
        QString dir = QFileDialog::getExistingDirectory(this, "Output Directory");
        if (!dir.isEmpty()) outEdit->setText(dir);
    });
    of->addRow("Output Directory:", outRow);
    layout->addWidget(outGroup);

    layout->addStretch();

    // Save button
    QPushButton* saveBtn = new QPushButton("💾  Save Settings", this);
    saveBtn->setObjectName("btnPrimary");
    saveBtn->setFixedHeight(40);
    connect(saveBtn, &QPushButton::clicked, this, [&cfg, chunkSpin, threadSpin,
                                                    directIOCheck, outEdit]() {
        cfg.setChunkSizeMB(chunkSpin->value());
        cfg.setThreadCount(threadSpin->value());
        cfg.setUseDirectIO(directIOCheck->isChecked());
        cfg.setOutputDirectory(outEdit->text());
        cfg.sync();
    });
    layout->addWidget(saveBtn);
}
