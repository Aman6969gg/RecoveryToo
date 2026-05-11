#include "RecoveryExplorerPage.h"
#include "../core/AppConfig.h"
#include "../core/Logger.h"
#include "../utils/FormatUtils.h"
#include "../utils/PathUtils.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QProgressDialog>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QFrame>
#include <QSet>
#include <QProcess>

// ─────────────────────────────────────────────────────────────────────────────
// RecoveryExplorerPage
//
// Shows all files found during the scan.
// The user can:
//   1. Filter by text or file type
//   2. Tick individual files (or use Select All / None / by Type)
//   3. Click "Recover Selected" to copy only the ticked files to a chosen folder
//
// The files are already written to the output directory by the scan worker.
// "Recover Selected" here means: copy them from the scan output dir to a
// user-chosen final destination (or just open the folder).
// ─────────────────────────────────────────────────────────────────────────────

RecoveryExplorerPage::RecoveryExplorerPage(QWidget* parent)
    : QWidget(parent)
    , m_model(new RecoveredFileModel(this))
    , m_proxy(new QSortFilterProxyModel(this))
{
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterKeyColumn(-1);

    m_outputDir = AppConfig::instance().outputDirectory();
    setupUi();
}

void RecoveryExplorerPage::setupUi()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);

    // ── Title ─────────────────────────────────────────────────────────────────
    QLabel* title = new QLabel("📂  Recovery Explorer", this);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #58A6FF;");
    layout->addWidget(title);

    setupToolbar(layout);

    // ── Table ─────────────────────────────────────────────────────────────────
    m_table = new QTableView(this);
    m_table->setModel(m_proxy);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setAlternatingRowColors(true);
    m_table->setSortingEnabled(true);
    m_table->verticalHeader()->hide();
    m_table->setShowGrid(false);

    // Double-click → preview
    connect(m_table, &QTableView::doubleClicked,
            this, &RecoveryExplorerPage::onTableDoubleClicked);

    QHeaderView* hdr = m_table->horizontalHeader();    hdr->setSectionResizeMode(RecoveredFileModel::ColSelect,     QHeaderView::Fixed);
    hdr->setSectionResizeMode(RecoveredFileModel::ColName,       QHeaderView::Interactive);
    hdr->setSectionResizeMode(RecoveredFileModel::ColType,       QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(RecoveredFileModel::ColExtension,  QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(RecoveredFileModel::ColSize,       QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(RecoveredFileModel::ColConfidence, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(RecoveredFileModel::ColDeletedAt,  QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(RecoveredFileModel::ColPath,       QHeaderView::Stretch);
    m_table->setColumnWidth(RecoveredFileModel::ColSelect, 32);

    layout->addWidget(m_table, 1);

    // ── Bottom bar ────────────────────────────────────────────────────────────
    QHBoxLayout* bottomBar = new QHBoxLayout();

    m_selectionLabel = new QLabel("0 of 0 selected", this);
    m_selectionLabel->setStyleSheet("color: #8B949E; font-size: 12px;");

    QPushButton* previewBtn = new QPushButton("👁  Preview", this);
    previewBtn->setFixedHeight(36);
    previewBtn->setToolTip("Double-click a file or select one and click Preview");
    connect(previewBtn, &QPushButton::clicked, this, [this]() {
        QModelIndex idx = m_table->currentIndex();
        if (!idx.isValid()) return;
        QModelIndex srcIdx = m_proxy->mapToSource(idx);
        if (!srcIdx.isValid()) return;
        const RecoveredFileEntry& e = m_model->entry(srcIdx.row());
        if (!e.path.isEmpty())
            emit filePreviewRequested(e.path);
    });

    m_recoverBtn = new QPushButton("💾  Recover Selected Files", this);
    m_recoverBtn->setObjectName("btnPrimary");
    m_recoverBtn->setFixedHeight(36);
    m_recoverBtn->setEnabled(false);
    m_recoverBtn->setStyleSheet(
        "QPushButton#btnPrimary {"
        "  background-color: #238636; border: 1px solid #2EA043;"
        "  color: #FFFFFF; font-weight: bold; border-radius: 6px; padding: 0 16px;"
        "}"
        "QPushButton#btnPrimary:hover { background-color: #2EA043; }"
        "QPushButton#btnPrimary:disabled { background-color: #21262D; color: #484F58; }");
    connect(m_recoverBtn, &QPushButton::clicked, this, &RecoveryExplorerPage::onRecoverSelected);

    QPushButton* openDirBtn = new QPushButton("📁  Open Output Folder", this);
    openDirBtn->setFixedHeight(36);
    connect(openDirBtn, &QPushButton::clicked, this, [this]() {
        // QDesktopServices::openUrl fails as root (no kfmclient/xdg-open).
        // Try common file managers directly, then fall back to showing the path.
        const QStringList managers = {
            "nautilus", "dolphin", "thunar", "nemo", "pcmanfm", "xdg-open"
        };
        bool launched = false;
        for (const QString& fm : managers) {
            if (QProcess::startDetached(fm, {m_outputDir})) {
                launched = true;
                break;
            }
        }
        if (!launched) {
            QMessageBox::information(this, "Output Folder",
                QString("Recovered files are in:\n\n%1\n\n"
                        "Open a terminal and run:\n  xdg-open \"%1\"")
                    .arg(m_outputDir));
        }
    });

    bottomBar->addWidget(m_selectionLabel, 1);
    bottomBar->addWidget(previewBtn);
    bottomBar->addWidget(openDirBtn);
    bottomBar->addWidget(m_recoverBtn);
    layout->addLayout(bottomBar);

    // ── Connect model signals ─────────────────────────────────────────────────
    connect(m_model, &RecoveredFileModel::selectionChanged,
            this, &RecoveryExplorerPage::onSelectionChanged);
}

void RecoveryExplorerPage::setupToolbar(QVBoxLayout* layout)
{
    QGroupBox* toolGroup = new QGroupBox("Filter & Selection", this);
    QVBoxLayout* tgl = new QVBoxLayout(toolGroup);
    tgl->setSpacing(8);

    // ── Row 1: text filter + type filter + count ──────────────────────────────
    QHBoxLayout* row1 = new QHBoxLayout();

    QLabel* filterLabel = new QLabel("Search:", this);
    m_filterEdit = new QLineEdit(this);
    m_filterEdit->setPlaceholderText("Filter by name, extension, path...");
    m_filterEdit->setClearButtonEnabled(true);
    connect(m_filterEdit, &QLineEdit::textChanged,
            m_proxy, &QSortFilterProxyModel::setFilterFixedString);

    QLabel* typeLabel = new QLabel("Type:", this);
    m_typeFilterCombo = new QComboBox(this);
    m_typeFilterCombo->addItem("All types", "");
    // Populated dynamically as files are added
    m_typeFilterCombo->setMinimumWidth(100);
    connect(m_typeFilterCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        QString ext = m_typeFilterCombo->currentData().toString();
        if (ext.isEmpty())
            m_proxy->setFilterKeyColumn(-1);
        else {
            m_proxy->setFilterKeyColumn(RecoveredFileModel::ColExtension);
            m_proxy->setFilterFixedString(ext);
        }
    });

    m_countLabel = new QLabel("0 files", this);
    m_countLabel->setStyleSheet("color: #00FF88; font-weight: bold; min-width: 70px;");
    m_countLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    row1->addWidget(filterLabel);
    row1->addWidget(m_filterEdit, 2);
    row1->addWidget(typeLabel);
    row1->addWidget(m_typeFilterCombo);
    row1->addWidget(m_countLabel);
    tgl->addLayout(row1);

    // ── Row 2: selection buttons ──────────────────────────────────────────────
    QHBoxLayout* row2 = new QHBoxLayout();

    auto makeBtn = [&](const QString& text, const QString& tip) {
        QPushButton* b = new QPushButton(text, this);
        b->setToolTip(tip);
        b->setFixedHeight(28);
        return b;
    };

    QPushButton* selAllBtn    = makeBtn("☑  Select All",    "Select all visible files for recovery");
    QPushButton* selNoneBtn   = makeBtn("☐  Select None",   "Deselect all files");
    QPushButton* selInvertBtn = makeBtn("⇄  Invert",        "Invert the current selection");
    QPushButton* clearBtn     = makeBtn("🗑  Clear List",    "Remove all entries from the list");

    connect(selAllBtn,    &QPushButton::clicked, m_model, &RecoveredFileModel::selectAll);
    connect(selNoneBtn,   &QPushButton::clicked, m_model, &RecoveredFileModel::selectNone);
    connect(selInvertBtn, &QPushButton::clicked, m_model, &RecoveredFileModel::invertSelection);
    connect(clearBtn,     &QPushButton::clicked, this,    &RecoveryExplorerPage::clearFiles);

    // Select by type dropdown
    QComboBox* selByTypeCombo = new QComboBox(this);
    selByTypeCombo->addItem("Select by type...", "");
    selByTypeCombo->setToolTip("Select all files of a specific type");
    selByTypeCombo->setMinimumWidth(140);

    QPushButton* applyTypeBtn = makeBtn("Apply", "Select only files of the chosen type");
    connect(applyTypeBtn, &QPushButton::clicked, this, [this, selByTypeCombo]() {
        QString ext = selByTypeCombo->currentData().toString();
        if (!ext.isEmpty())
            m_model->selectByExtension(ext);
    });

    // Keep selByTypeCombo in sync with available types
    connect(m_model, &RecoveredFileModel::selectionChanged,
            this, [this, selByTypeCombo](int, int) {
                // Rebuild type list from current entries
                QSet<QString> seen;
                for (int r = 0; r < m_model->rowCount(); r++) {
                    QString ext = m_model->entry(r).extension.toLower();
                    if (!ext.isEmpty() && !seen.contains(ext)) {
                        seen.insert(ext);
                    }
                }
                // Only rebuild if count changed
                if (selByTypeCombo->count() - 1 != seen.size()) {
                    selByTypeCombo->clear();
                    selByTypeCombo->addItem("Select by type...", "");
                    QStringList sorted = QStringList(seen.begin(), seen.end());
                    sorted.sort();
                    for (const QString& e : sorted)
                        selByTypeCombo->addItem(e.toUpper(), e);
                }
            });

    row2->addWidget(selAllBtn);
    row2->addWidget(selNoneBtn);
    row2->addWidget(selInvertBtn);
    row2->addWidget(new QFrame(this));  // spacer
    row2->addWidget(selByTypeCombo);
    row2->addWidget(applyTypeBtn);
    row2->addStretch();
    row2->addWidget(clearBtn);
    tgl->addLayout(row2);

    layout->addWidget(toolGroup);
}

void RecoveryExplorerPage::addFile(const RecoveredFileEntry& entry)
{
    m_model->addFile(entry);
    m_countLabel->setText(QString("%1 files").arg(m_model->rowCount()));

    // Update output dir from the entry path
    if (!entry.path.isEmpty())
        m_outputDir = QFileInfo(entry.path).absolutePath();
}

void RecoveryExplorerPage::clearFiles()
{
    m_model->clear();
    m_countLabel->setText("0 files");
}

void RecoveryExplorerPage::onSelectionChanged(int selected, int total)
{
    m_selectionLabel->setText(QString("%1 of %2 selected").arg(selected).arg(total));
    m_recoverBtn->setEnabled(selected > 0);
    m_recoverBtn->setText(selected > 0
        ? QString("💾  Recover %1 File%2").arg(selected).arg(selected == 1 ? "" : "s")
        : "💾  Recover Selected Files");
}

void RecoveryExplorerPage::onTableDoubleClicked(const QModelIndex& index)
{
    if (!index.isValid()) return;
    QModelIndex srcIdx = m_proxy->mapToSource(index);
    if (!srcIdx.isValid()) return;
    const RecoveredFileEntry& e = m_model->entry(srcIdx.row());
    if (!e.path.isEmpty())
        emit filePreviewRequested(e.path);
}

void RecoveryExplorerPage::onRecoverSelected()
{
    QVector<RecoveredFileEntry> selected = m_model->selectedEntries();
    if (selected.isEmpty()) return;

    // Ask user where to copy the files
    QString destDir = QFileDialog::getExistingDirectory(
        this,
        QString("Choose destination for %1 file(s)").arg(selected.size()),
        QDir::homePath());

    if (destDir.isEmpty()) return;

    // Confirm
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Confirm Recovery",
        QString("Copy <b>%1 file(s)</b> to:<br><code>%2</code>")
            .arg(selected.size()).arg(destDir),
        QMessageBox::Yes | QMessageBox::Cancel);
    if (reply != QMessageBox::Yes) return;

    // Progress dialog
    QProgressDialog progress(
        "Copying recovered files...", "Cancel", 0, selected.size(), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);

    int copied = 0, failed = 0;
    for (int i = 0; i < selected.size(); i++) {
        progress.setValue(i);
        if (progress.wasCanceled()) break;

        const RecoveredFileEntry& entry = selected[i];
        progress.setLabelText(QString("Copying: %1").arg(entry.name));

        if (!QFile::exists(entry.path)) {
            LOG_WARN_CAT("EXPLORER", QString("Source not found: %1").arg(entry.path));
            ++failed;
            continue;
        }

        // Build destination path — preserve subdirectory structure (ext4/ or carved/)
        QString relPath = entry.path;
        // Strip the scan output prefix to get relative path
        QString destPath = destDir + "/" + entry.name;
        destPath = PathUtils::ensureUnique(destPath);

        if (QFile::copy(entry.path, destPath)) {
            ++copied;
            LOG_FORENSIC(QString("Exported: %1 → %2").arg(entry.path, destPath));
        } else {
            ++failed;
            LOG_WARN_CAT("EXPLORER", QString("Copy failed: %1").arg(entry.path));
        }
    }

    progress.setValue(selected.size());

    // Result summary
    QString msg = QString("<b>%1 file(s) copied</b> to:<br><code>%2</code>").arg(copied).arg(destDir);
    if (failed > 0)
        msg += QString("<br><br><span style='color:#F78166'>%1 file(s) failed</span> "
                       "(source may have been deleted or moved)").arg(failed);

    QMessageBox::information(this, "Recovery Complete", msg);
    LOG_INFO_CAT("EXPLORER", QString("Recovery export: %1 copied, %2 failed").arg(copied).arg(failed));
}
