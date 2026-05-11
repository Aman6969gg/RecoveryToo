#include "ScanConfigPage.h"
#include "../core/AppConfig.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QFileDialog>
#include <QThread>
#include <QMessageBox>
#include <QLabel>
#include <QScrollArea>
#include <QFrame>

ScanConfigPage::ScanConfigPage(QWidget* parent) : QWidget(parent) { setupUi(); }

void ScanConfigPage::setupUi()
{
    // ── Outer scroll area so the page fits on small screens ───────────────────
    QVBoxLayout* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    QScrollArea* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    outerLayout->addWidget(scroll);

    QWidget* content = new QWidget(scroll);
    scroll->setWidget(content);

    QVBoxLayout* layout = new QVBoxLayout(content);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    // ── Title ─────────────────────────────────────────────────────────────────
    QLabel* title = new QLabel("⚙  Scan Configuration", content);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #58A6FF;");
    layout->addWidget(title);

    // ── Target Device ─────────────────────────────────────────────────────────
    QGroupBox* devGroup = new QGroupBox("Target Device", content);
    QFormLayout* devForm = new QFormLayout(devGroup);
    m_deviceLabel = new QLabel("(no device selected — go to Device Selection first)", devGroup);
    m_deviceLabel->setStyleSheet("color: #F78166; font-weight: bold;");
    devForm->addRow("Device:", m_deviceLabel);
    layout->addWidget(devGroup);

    // ── Scan Method ───────────────────────────────────────────────────────────
    QGroupBox* scanGroup = new QGroupBox("Scan Method", content);
    QFormLayout* scanForm = new QFormLayout(scanGroup);

    m_scanTypeCombo = new QComboBox(scanGroup);
    m_scanTypeCombo->addItems({
        "Full Scan  (EXT4 Inodes + Deep Carving)",
        "Quick Scan  (EXT4 Inodes Only — fast)",
        "Deep Scan  (Raw Carving Only — most thorough)"
    });
    m_scanTypeCombo->setToolTip(
        "Full Scan: EXT4 inode recovery + deep file carving.\n"
        "Quick Scan: Only reads EXT4 inode tables — very fast.\n"
        "Deep Scan: Reads every byte for file signatures — slowest, finds the most.");
    scanForm->addRow("Scan Type:", m_scanTypeCombo);

    connect(m_scanTypeCombo, &QComboBox::currentIndexChanged, this, [this](int idx) {
        m_ext4Check->setChecked(idx == 0 || idx == 1);
        m_deepScanCheck->setChecked(idx == 0 || idx == 2);
    });

    m_ext4Check = new QCheckBox("EXT4 Inode Recovery", scanGroup);
    m_ext4Check->setChecked(AppConfig::instance().ext4Recovery());
    m_ext4Check->setToolTip(
        "Scans EXT4 inode tables for deleted files.\n"
        "Fast — only reads inode tables, not the full disk.\n"
        "Recovers original filenames and metadata when possible.");
    scanForm->addRow("", m_ext4Check);

    m_deepScanCheck = new QCheckBox("Deep File Carving", scanGroup);
    m_deepScanCheck->setChecked(AppConfig::instance().deepScan());
    m_deepScanCheck->setToolTip(
        "Reads every byte of the disk looking for file magic bytes.\n"
        "Works on formatted, corrupted, or non-EXT4 partitions.\n"
        "Slow but finds the most files.");
    scanForm->addRow("", m_deepScanCheck);

    m_directIOCheck = new QCheckBox("Use O_DIRECT  (bypass page cache)", scanGroup);
    m_directIOCheck->setChecked(AppConfig::instance().useDirectIO());
    m_directIOCheck->setToolTip(
        "Bypasses the Linux kernel page cache.\n"
        "Use for forensic accuracy. Leave OFF for normal recovery.");
    scanForm->addRow("", m_directIOCheck);

    m_threadSpin = new QSpinBox(scanGroup);
    m_threadSpin->setRange(1, QThread::idealThreadCount());
    m_threadSpin->setValue(AppConfig::instance().threadCount());
    m_threadSpin->setToolTip("Number of parallel worker threads. Default = CPU cores - 1.");
    scanForm->addRow("Worker Threads:", m_threadSpin);

    layout->addWidget(scanGroup);

    // ── File Type Filter ──────────────────────────────────────────────────────
    setupFileTypePanel(content, layout);

    // ── Output Directory ──────────────────────────────────────────────────────
    QGroupBox* outGroup = new QGroupBox("Output Directory", content);
    outGroup->setToolTip("Recovered files are written here. Use a DIFFERENT disk than the source.");
    QHBoxLayout* outLayout = new QHBoxLayout(outGroup);
    m_outputEdit = new QLineEdit(AppConfig::instance().outputDirectory(), outGroup);
    QPushButton* browseBtn = new QPushButton("Browse...", outGroup);
    connect(browseBtn, &QPushButton::clicked, this, [this]() {
        QString dir = QFileDialog::getExistingDirectory(this, "Select Output Directory",
                                                         m_outputEdit->text());
        if (!dir.isEmpty()) m_outputEdit->setText(dir);
    });
    outLayout->addWidget(m_outputEdit, 1);
    outLayout->addWidget(browseBtn);
    layout->addWidget(outGroup);

    // ── Info ──────────────────────────────────────────────────────────────────
    QLabel* infoLabel = new QLabel(
        "ℹ  Hover over any option for details.  "
        "⚠  Never save recovered files to the disk being scanned.", content);
    infoLabel->setStyleSheet(
        "color: #8B949E; font-size: 11px;"
        "background-color: #161B22; border: 1px solid #30363D;"
        "border-radius: 4px; padding: 8px;");
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);

    layout->addStretch();

    // ── Start Button ──────────────────────────────────────────────────────────
    QPushButton* startBtn = new QPushButton("🚀  Start Recovery Scan", content);
    startBtn->setObjectName("btnPrimary");
    startBtn->setFixedHeight(48);
    startBtn->setStyleSheet(
        "QPushButton#btnPrimary {"
        "  background-color: #238636; border: 1px solid #2EA043;"
        "  color: #FFFFFF; font-size: 15px; font-weight: bold; border-radius: 6px;"
        "}"
        "QPushButton#btnPrimary:hover { background-color: #2EA043; }"
        "QPushButton#btnPrimary:disabled { background-color: #21262D; color: #484F58; }");

    connect(startBtn, &QPushButton::clicked, this, [this]() {
        if (m_devicePath.isEmpty()) {
            QMessageBox::warning(this, "No Device Selected",
                "Please go to <b>Device Selection</b> and select a disk or partition first.");
            return;
        }
        if (!m_ext4Check->isChecked() && !m_deepScanCheck->isChecked()) {
            QMessageBox::warning(this, "No Scan Method",
                "Please enable at least one scan method.");
            return;
        }
        if (m_outputEdit->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, "No Output Directory",
                "Please set an output directory for recovered files.");
            return;
        }
        emit scanStarted();
    });
    layout->addWidget(startBtn);
}

void ScanConfigPage::setupFileTypePanel(QWidget* parent, QVBoxLayout* layout)
{
    QGroupBox* group = new QGroupBox("File Types to Recover", parent);
    group->setToolTip("Select which file types to look for. Uncheck types you don't need to speed up recovery.");
    QVBoxLayout* groupLayout = new QVBoxLayout(group);

    // ── Select All / None ─────────────────────────────────────────────────────
    QHBoxLayout* topRow = new QHBoxLayout();
    m_allTypesCheck = new QCheckBox("All file types", group);
    m_allTypesCheck->setChecked(true);
    m_allTypesCheck->setStyleSheet("font-weight: bold; color: #58A6FF;");
    m_allTypesCheck->setToolTip("When checked, all file types are recovered. "
                                 "Uncheck to select specific types only.");

    QPushButton* selectAllBtn  = new QPushButton("Select All",  group);
    QPushButton* selectNoneBtn = new QPushButton("Select None", group);
    selectAllBtn->setFixedWidth(90);
    selectNoneBtn->setFixedWidth(90);

    topRow->addWidget(m_allTypesCheck);
    topRow->addStretch();
    topRow->addWidget(selectAllBtn);
    topRow->addWidget(selectNoneBtn);
    groupLayout->addLayout(topRow);

    // ── Separator ─────────────────────────────────────────────────────────────
    QFrame* sep = new QFrame(group);
    sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("color: #30363D;");
    groupLayout->addWidget(sep);

    // ── File type categories ──────────────────────────────────────────────────
    // Structure: { category label, { {display, extension, tooltip}, ... } }
    struct TypeEntry { QString label; QString ext; QString tip; };
    struct Category  { QString name; QString icon; QList<TypeEntry> types; };

    const QList<Category> categories = {
        { "Images", "🖼", {
            { "JPEG",  "jpg",  "Joint Photographic Experts Group — photos, camera images" },
            { "PNG",   "png",  "Portable Network Graphics — screenshots, graphics" },
            { "WebP",  "webp", "Google WebP — modern web images" },
            { "HEIF",  "heif", "High Efficiency Image Format — iPhone photos" },
            { "RAW",   "raw",  "Camera RAW — unprocessed sensor data (CR2, NEF, ARW)" },
            { "BMP",   "bmp",  "Windows Bitmap" },
            { "GIF",   "gif",  "Graphics Interchange Format — animations" },
            { "TIFF",  "tiff", "Tagged Image File Format — high quality images" },
        }},
        { "Documents", "📄", {
            { "PDF",   "pdf",  "Portable Document Format" },
            { "DOCX",  "docx", "Microsoft Word document" },
            { "XLSX",  "xlsx", "Microsoft Excel spreadsheet" },
            { "PPTX",  "pptx", "Microsoft PowerPoint presentation" },
            { "ODT",   "odt",  "OpenDocument Text (LibreOffice Writer)" },
            { "ODS",   "ods",  "OpenDocument Spreadsheet (LibreOffice Calc)" },
            { "TXT",   "txt",  "Plain text file" },
            { "CSV",   "csv",  "Comma-separated values" },
        }},
        { "Archives", "📦", {
            { "ZIP",   "zip",  "ZIP archive (also DOCX/XLSX/PPTX containers)" },
            { "RAR",   "rar",  "RAR archive" },
            { "7-Zip", "7z",   "7-Zip archive" },
            { "TAR",   "tar",  "Unix tape archive" },
            { "GZ",    "gz",   "Gzip compressed file" },
            { "DEB",   "deb",  "Debian package" },
        }},
        { "Video", "🎬", {
            { "MP4",   "mp4",  "MPEG-4 video" },
            { "MKV",   "mkv",  "Matroska video container" },
            { "AVI",   "avi",  "Audio Video Interleave" },
            { "MOV",   "mov",  "Apple QuickTime movie" },
            { "WebM",  "webm", "WebM video (VP8/VP9)" },
        }},
        { "Audio", "🎵", {
            { "MP3",   "mp3",  "MPEG Layer 3 audio" },
            { "WAV",   "wav",  "Waveform Audio File" },
            { "FLAC",  "flac", "Free Lossless Audio Codec" },
            { "OGG",   "ogg",  "Ogg Vorbis audio" },
            { "AAC",   "aac",  "Advanced Audio Coding" },
        }},
        { "Linux / System", "🐧", {
            { "ELF",   "elf",  "Executable and Linkable Format — Linux binaries" },
            { "SO",    "so",   "Shared library (.so)" },
            { "DEB",   "deb",  "Debian package" },
            { "SH",    "sh",   "Shell script" },
            { "PY",    "py",   "Python script" },
        }},
        { "Database", "🗄", {
            { "SQLite","sqlite","SQLite database" },
            { "SQL",   "sql",  "SQL dump file" },
        }},
    };

    // Build grid of checkboxes, 4 columns per category
    for (const Category& cat : categories) {
        QLabel* catLabel = new QLabel(QString("%1  %2").arg(cat.icon, cat.name), group);
        catLabel->setStyleSheet(
            "color: #58A6FF; font-weight: bold; font-size: 12px;"
            "margin-top: 8px;");
        groupLayout->addWidget(catLabel);

        QWidget* grid = new QWidget(group);
        QGridLayout* gl = new QGridLayout(grid);
        gl->setContentsMargins(8, 0, 0, 0);
        gl->setHorizontalSpacing(16);
        gl->setVerticalSpacing(4);

        int col = 0, row = 0;
        for (const TypeEntry& t : cat.types) {
            QCheckBox* cb = new QCheckBox(t.label, grid);
            cb->setChecked(true);
            cb->setToolTip(QString("%1\nExtension: .%2").arg(t.tip, t.ext));
            gl->addWidget(cb, row, col);
            m_typeChecks[t.ext] = cb;

            // When any individual box is unchecked, uncheck "All types"
            connect(cb, &QCheckBox::toggled, this, [this](bool) {
                // Block signal to avoid recursion
                QSignalBlocker blocker(m_allTypesCheck);
                bool allChecked = true;
                for (auto* c : m_typeChecks)
                    if (!c->isChecked()) { allChecked = false; break; }
                m_allTypesCheck->setChecked(allChecked);
            });

            col++;
            if (col >= 4) { col = 0; row++; }
        }
        groupLayout->addWidget(grid);
    }

    // ── Select All / None button logic ────────────────────────────────────────
    connect(selectAllBtn, &QPushButton::clicked, this, [this]() {
        for (auto* cb : m_typeChecks) cb->setChecked(true);
        QSignalBlocker b(m_allTypesCheck);
        m_allTypesCheck->setChecked(true);
    });
    connect(selectNoneBtn, &QPushButton::clicked, this, [this]() {
        for (auto* cb : m_typeChecks) cb->setChecked(false);
        QSignalBlocker b(m_allTypesCheck);
        m_allTypesCheck->setChecked(false);
    });
    connect(m_allTypesCheck, &QCheckBox::toggled, this, [this](bool checked) {
        for (auto* cb : m_typeChecks) cb->setChecked(checked);
    });

    layout->addWidget(group);
}

QStringList ScanConfigPage::selectedExtensions() const
{
    // Empty list = all types (when "All file types" is checked)
    if (m_allTypesCheck && m_allTypesCheck->isChecked())
        return {};

    QStringList result;
    for (auto it = m_typeChecks.constBegin(); it != m_typeChecks.constEnd(); ++it) {
        if (it.value()->isChecked())
            result.append(it.key());
    }
    return result;
}

void ScanConfigPage::setDevice(const QString& devicePath)
{
    m_devicePath = devicePath;
    m_deviceLabel->setText(QString("✅  %1").arg(devicePath));
    m_deviceLabel->setStyleSheet("color: #00FF88; font-weight: bold;");
}

ScanSession ScanConfigPage::buildSession() const
{
    ScanSession session;
    session.targetPartition   = m_devicePath;
    session.outputDirectory   = m_outputEdit->text().trimmed();
    session.targetExtensions  = selectedExtensions();

    bool doExt4  = m_ext4Check->isChecked();
    bool doCarve = m_deepScanCheck->isChecked();

    if (doExt4 && doCarve)       session.scanType = ScanType::FullScan;
    else if (doExt4 && !doCarve) session.scanType = ScanType::QuickScan;
    else                          session.scanType = ScanType::DeepScan;

    return session;
}
