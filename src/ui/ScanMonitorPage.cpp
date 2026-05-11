#include "ScanMonitorPage.h"
#include "../utils/FormatUtils.h"
#include "../core/Logger.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QThreadPool>
#include <QDateTime>
#include <QTimer>
#include <QScrollBar>

ScanMonitorPage::ScanMonitorPage(DiskManager* disk, QWidget* parent)
    : QWidget(parent), m_disk(disk)
{
    setupUi();
    setupLogTimer();
}

void ScanMonitorPage::setupUi()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    QLabel* title = new QLabel("📡  Live Scan Monitor", this);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #58A6FF;");
    layout->addWidget(title);

    // ── Progress group ────────────────────────────────────────────────────────
    QGroupBox* progGroup = new QGroupBox("Scan Progress", this);
    QVBoxLayout* pgl = new QVBoxLayout(progGroup);

    m_progressBar = new QProgressBar(progGroup);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setFixedHeight(24);
    m_progressBar->setFormat("%p%");
    pgl->addWidget(m_progressBar);

    m_statusLabel = new QLabel("Idle — configure a scan and press Start.", progGroup);
    m_statusLabel->setStyleSheet("color: #8B949E; font-size: 13px;");
    // Explicit arrow cursor so it never inherits IBeam from nearby text widgets
    m_statusLabel->setCursor(Qt::ArrowCursor);
    pgl->addWidget(m_statusLabel);

    m_statsLabel = new QLabel("Files found: 0", progGroup);
    m_statsLabel->setStyleSheet("color: #00FF88; font-weight: bold; font-size: 14px;");
    m_statsLabel->setCursor(Qt::ArrowCursor);
    pgl->addWidget(m_statsLabel);

    layout->addWidget(progGroup);

    // ── Controls ──────────────────────────────────────────────────────────────
    // IMPORTANT: buttons must have explicit ArrowCursor set.
    // Without it, Qt inherits the IBeamCursor from the QPlainTextEdit below
    // and the cursor turns into a caret when hovering over the buttons.
    QHBoxLayout* ctrlLayout = new QHBoxLayout();

    m_pauseBtn = new QPushButton("⏸  Pause", this);
    m_pauseBtn->setFixedHeight(36);
    m_pauseBtn->setEnabled(false);
    m_pauseBtn->setCursor(Qt::ArrowCursor);   // ← fix caret cursor
    m_pauseBtn->setStyleSheet(
        "QPushButton { background-color: #21262D; border: 1px solid #30363D;"
        "  color: #E6EDF3; font-weight: bold; border-radius: 6px; padding: 0 16px; }"
        "QPushButton:hover { background-color: #30363D; border-color: #58A6FF; color: #58A6FF; }"
        "QPushButton:disabled { color: #484F58; border-color: #21262D; }");

    m_cancelBtn = new QPushButton("⏹  Cancel Scan", this);
    m_cancelBtn->setFixedHeight(36);
    m_cancelBtn->setEnabled(false);
    m_cancelBtn->setCursor(Qt::ArrowCursor);  // ← fix caret cursor
    m_cancelBtn->setStyleSheet(
        "QPushButton { background-color: #DA3633; border: 1px solid #F85149;"
        "  color: #FFFFFF; font-weight: bold; border-radius: 6px; padding: 0 16px; }"
        "QPushButton:hover { background-color: #F85149; }"
        "QPushButton:disabled { background-color: #21262D; color: #484F58;"
        "  border-color: #21262D; }");

    m_newScanBtn = new QPushButton("🔄  New Scan", this);
    m_newScanBtn->setFixedHeight(36);
    m_newScanBtn->setVisible(false);
    m_newScanBtn->setCursor(Qt::ArrowCursor);  // ← fix caret cursor
    m_newScanBtn->setStyleSheet(
        "QPushButton { background-color: #1F3A5F; border: 1px solid #58A6FF;"
        "  color: #58A6FF; font-weight: bold; border-radius: 6px; padding: 0 16px; }"
        "QPushButton:hover { background-color: #2D5A8E; }");

    connect(m_pauseBtn,   &QPushButton::clicked, this, &ScanMonitorPage::onPauseClicked);
    connect(m_cancelBtn,  &QPushButton::clicked, this, &ScanMonitorPage::onCancelClicked);
    connect(m_newScanBtn, &QPushButton::clicked, this, [this]() {
        m_progressBar->setValue(0);
        m_progressBar->setStyleSheet("");
        m_statusLabel->setText("Idle — configure a scan and press Start.");
        m_statusLabel->setStyleSheet("color: #8B949E; font-size: 13px;");
        m_statsLabel->setText("Files found: 0");
        m_logView->clear();
        m_logBuffer.clear();
        m_filesFound = 0;
        m_paused     = false;
        m_newScanBtn->setVisible(false);
        emit requestNavigateTo(2);
    });

    ctrlLayout->addWidget(m_pauseBtn);
    ctrlLayout->addWidget(m_cancelBtn);
    ctrlLayout->addStretch();
    ctrlLayout->addWidget(m_newScanBtn);
    layout->addLayout(ctrlLayout);

    // ── Live log ──────────────────────────────────────────────────────────────
    QGroupBox* logGroup = new QGroupBox("Live Log", this);
    logGroup->setCursor(Qt::ArrowCursor);
    QVBoxLayout* lgl = new QVBoxLayout(logGroup);

    m_logView = new QPlainTextEdit(logGroup);
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(2000);
    // Explicit IBeam only on the text widget itself, not its parent
    m_logView->setCursor(Qt::IBeamCursor);
    m_logView->setStyleSheet(
        "QPlainTextEdit {"
        "  background-color: #0D1117;"
        "  color: #00FF88;"
        "  font-family: 'JetBrains Mono', 'Courier New', monospace;"
        "  font-size: 12px;"
        "  border: 1px solid #30363D;"
        "  border-radius: 6px;"
        "}");
    lgl->addWidget(m_logView);
    layout->addWidget(logGroup, 1);

    // ── Subscribe to logger ───────────────────────────────────────────────────
    // Buffer incoming log messages and flush to the widget on a timer.
    // This decouples the worker thread's log rate from the UI repaint rate.
    // Without this, appendHtml() is called hundreds of times per second,
    // causing the UI thread to spend all its time repainting text.
    connect(&Logger::instance(), &Logger::logMessage,
            this, [this](const LogEntry& entry) {
                // Format the line — plain text, no HTML (much faster to append)
                QString prefix;
                switch (entry.level) {
                case LogLevel::ERROR:    prefix = "[ERR] "; break;
                case LogLevel::WARN:     prefix = "[WRN] "; break;
                case LogLevel::FORENSIC: prefix = "[FOR] "; break;
                default:                 prefix = "[   ] "; break;
                }
                QString line = prefix
                    + entry.timestamp.toString("HH:mm:ss.zzz")
                    + "  " + entry.message;

                QMutexLocker lock(&m_logMutex);
                m_logBuffer.append(line);
                // Hard cap: if buffer grows too large, drop oldest entries
                if (m_logBuffer.size() > 500)
                    m_logBuffer.removeFirst();
            }, Qt::QueuedConnection);
}

void ScanMonitorPage::setupLogTimer()
{
    // Flush the log buffer to the widget at 10 Hz (every 100 ms).
    // This means the UI repaints the log at most 10 times per second
    // regardless of how fast the worker is logging.
    m_logFlushTimer = new QTimer(this);
    m_logFlushTimer->setInterval(100);
    connect(m_logFlushTimer, &QTimer::timeout, this, &ScanMonitorPage::flushLogBuffer);
    m_logFlushTimer->start();
}

void ScanMonitorPage::flushLogBuffer()
{
    QStringList lines;
    {
        QMutexLocker lock(&m_logMutex);
        if (m_logBuffer.isEmpty()) return;
        lines = std::move(m_logBuffer);
        m_logBuffer.clear();
    }

    // Batch all pending lines into a single appendPlainText call.
    // One repaint instead of N repaints.
    bool atBottom = (m_logView->verticalScrollBar()->value() >=
                     m_logView->verticalScrollBar()->maximum() - 4);

    // Temporarily disable updates to batch the text insertion
    m_logView->setUpdatesEnabled(false);
    for (const QString& line : lines)
        m_logView->appendPlainText(line);
    m_logView->setUpdatesEnabled(true);

    // Auto-scroll only if the user was already at the bottom
    if (atBottom)
        m_logView->verticalScrollBar()->setValue(
            m_logView->verticalScrollBar()->maximum());
}

void ScanMonitorPage::startScan(const ScanSession& session)
{
    if (m_worker) return;

    m_filesFound = 0;
    m_paused     = false;
    m_progressBar->setValue(0);
    m_progressBar->setStyleSheet("");
    m_statusLabel->setText("🔍  Initialising scan...");
    m_statusLabel->setStyleSheet("color: #E6EDF3; font-size: 13px;");
    m_statsLabel->setText("Files found: 0");
    m_logView->clear();
    {
        QMutexLocker lock(&m_logMutex);
        m_logBuffer.clear();
    }
    m_pauseBtn->setEnabled(true);
    m_pauseBtn->setText("⏸  Pause");
    m_cancelBtn->setEnabled(true);
    m_newScanBtn->setVisible(false);

    m_worker = new ScanWorker(m_disk, session);
    connect(m_worker, &ScanWorker::progress,
            this, &ScanMonitorPage::onProgress,      Qt::QueuedConnection);
    connect(m_worker, &ScanWorker::fileFound,
            this, &ScanMonitorPage::onFileFound,     Qt::QueuedConnection);
    connect(m_worker, &ScanWorker::finished,
            this, &ScanMonitorPage::onFinished,      Qt::QueuedConnection);
    connect(m_worker, &ScanWorker::statusMessage,
            this, &ScanMonitorPage::onStatusMessage, Qt::QueuedConnection);
    connect(m_worker, &ScanWorker::errorOccurred,
            this, [this](const QString& msg) {
                QMutexLocker lock(&m_logMutex);
                m_logBuffer.append("[ERR] " + msg);
            }, Qt::QueuedConnection);

    QThreadPool::globalInstance()->start(m_worker);
}

void ScanMonitorPage::onProgress(int percent, qint64 done, qint64 total)
{
    m_progressBar->setValue(percent);
    m_statusLabel->setText(
        QString("🔬  Scanning: %1 / %2  (%3%)")
            .arg(FormatUtils::formatSize(done),
                 FormatUtils::formatSize(total))
            .arg(percent));
}

void ScanMonitorPage::onFileFound(const QString& path, const QString& type, qint64 size)
{
    ++m_filesFound;
    m_statsLabel->setText(QString("Files found: %1").arg(m_filesFound));

    RecoveredFileEntry entry;
    entry.path       = path;
    entry.type       = type;
    entry.size       = size;
    entry.name       = path.section('/', -1);
    entry.extension  = path.section('.', -1).toLower();
    entry.confidence = (type == "EXT4") ? 0.90 : 0.65;
    entry.selected   = true;

    emit fileFound(entry);
}

void ScanMonitorPage::onFinished(int count, bool wasCancelled)
{
    // Flush any remaining buffered log lines immediately
    flushLogBuffer();

    if (wasCancelled) {
        m_progressBar->setStyleSheet(
            "QProgressBar::chunk { background: #DA3633; border-radius: 5px; }");
        m_statusLabel->setText(
            QString("⏹  Scan cancelled — %1 file(s) recovered").arg(count));
        m_statusLabel->setStyleSheet("color: #F78166; font-size: 13px;");
    } else {
        m_progressBar->setValue(100);
        m_progressBar->setStyleSheet(
            "QProgressBar::chunk { background: qlineargradient(x1:0,y1:0,x2:1,y2:0,"
            "stop:0 #238636, stop:1 #00FF88); border-radius: 5px; }");
        m_statusLabel->setText(
            QString("✅  Scan complete — %1 file(s) recovered").arg(count));
        m_statusLabel->setStyleSheet("color: #00FF88; font-size: 13px;");
    }

    m_statsLabel->setText(QString("Total files found: %1").arg(m_filesFound));
    m_pauseBtn->setEnabled(false);
    m_cancelBtn->setEnabled(false);
    m_cancelBtn->setText("⏹  Cancel Scan");
    m_newScanBtn->setVisible(true);

    delete m_worker;
    m_worker = nullptr;
}

void ScanMonitorPage::onStatusMessage(const QString& msg)
{
    m_statusLabel->setText(msg);
}

void ScanMonitorPage::onPauseClicked()
{
    if (!m_worker) return;
    m_paused = !m_paused;
    if (m_paused) {
        m_worker->pause();
        m_pauseBtn->setText("▶  Resume");
        m_statusLabel->setText("⏸  Scan paused — click Resume to continue.");
        m_statusLabel->setStyleSheet("color: #E3B341; font-size: 13px;");
    } else {
        m_worker->resume();
        m_pauseBtn->setText("⏸  Pause");
        m_statusLabel->setStyleSheet("color: #E6EDF3; font-size: 13px;");
    }
}

void ScanMonitorPage::onCancelClicked()
{
    if (!m_worker) return;

    m_cancelBtn->setEnabled(false);
    m_cancelBtn->setText("Cancelling...");
    m_statusLabel->setText("⏹  Cancelling — waiting for current chunk to finish...");
    m_statusLabel->setStyleSheet("color: #F78166; font-size: 13px;");

    m_worker->cancel();

    if (m_paused) {
        m_paused = false;
        m_worker->resume();
    }
}
