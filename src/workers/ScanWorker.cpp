#include "ScanWorker.h"
#include "Logger.h"

ScanWorker::ScanWorker(DiskManager* disk, ScanSession session, QObject* parent)
    : QObject(parent)
    , QRunnable()
    , m_disk(disk)
    , m_session(std::move(session))
{
    setAutoDelete(false);
}

void ScanWorker::run()
{
    LOG_INFO_CAT("WORKER", QString("Scan started on %1").arg(m_session.targetPartition));
    emit started();
    emit statusMessage(QString("🔍  Scan started on %1").arg(m_session.targetPartition));

    m_session.status     = ScanStatus::Running;
    m_session.totalBytes = static_cast<quint64>(m_disk->deviceSize());

    // ── Phase 1: EXT4 inode recovery ─────────────────────────────────────────
    bool doExt4  = (m_session.scanType == ScanType::FullScan ||
                    m_session.scanType == ScanType::QuickScan);
    bool doCarve = (m_session.scanType == ScanType::FullScan ||
                    m_session.scanType == ScanType::DeepScan);

    if (doExt4)  runExt4Scan();
    if (doCarve && !m_cancelled.load()) runCarvingScan();

    m_session.endTime = QDateTime::currentDateTime();

    if (m_cancelled.load()) {
        m_session.status = ScanStatus::Cancelled;
        LOG_INFO_CAT("WORKER", QString("Scan cancelled: %1 files found").arg(m_session.filesFound));
        emit statusMessage(QString("⏹  Scan cancelled — %1 files found").arg(m_session.filesFound));
    } else {
        m_session.status = ScanStatus::Completed;
        LOG_INFO_CAT("WORKER", QString("Scan finished: %1 files found").arg(m_session.filesFound));
        emit statusMessage(QString("✅  Scan complete — %1 files found").arg(m_session.filesFound));
    }
    emit finished(m_session.filesFound, m_cancelled.load());
}

void ScanWorker::runExt4Scan()
{
    emit statusMessage("📂  Initializing EXT4 parser...");
    LOG_INFO_CAT("WORKER", "Starting EXT4 inode recovery");

    Ext4Parser parser(m_disk);

    // Inject our cancel flag so parser stops immediately when worker is cancelled
    parser.setCancelFlag(&m_cancelled);

    // Direct connection — both on the same worker thread
    connect(&parser, &Ext4Parser::statusMessage,
            this, &ScanWorker::statusMessage, Qt::DirectConnection);
    connect(&parser, &Ext4Parser::scanProgress,
            this, [this](int done, int total) {
                int pct = total > 0 ? (done * 100 / total) : 0;
                qint64 scanned = static_cast<qint64>(done) *
                                 (m_disk->deviceSize() / qMax(1, total));
                emit progress(pct, scanned, m_disk->deviceSize());
            }, Qt::DirectConnection);

    if (!parser.initialize()) {
        emit statusMessage("⚠  EXT4: no valid filesystem found — skipping inode recovery");
        LOG_WARN_CAT("WORKER", "EXT4 parser init failed");
        return;
    }

    emit statusMessage(QString("📊  EXT4: scanning %1 block groups for deleted inodes...")
                           .arg(parser.groups().size()));

    RecoveryManager recovery(m_disk);
    connect(&recovery, &RecoveryManager::fileRecovered,
            this, [this](const QString& path, qint64 size) {
                emit fileFound(path, "EXT4", size);
            }, Qt::DirectConnection);

    parser.scanDeletedFiles([&](const RecoveredInode& inode) {
        if (m_cancelled.load()) return;
        // Apply extension filter
        if (!m_session.targetExtensions.isEmpty() &&
            !m_session.targetExtensions.contains(inode.guessedExtension, Qt::CaseInsensitive))
            return;
        recovery.recoverInode(inode, m_session.outputDirectory + "/ext4",
                               parser.superblock());
        m_session.filesFound++;
        emit statusMessage(QString("💾  EXT4: recovered inode %1 (%2)")
                               .arg(inode.inodeNumber)
                               .arg(inode.guessedExtension));
    });

    LOG_INFO_CAT("WORKER", QString("EXT4 scan done: %1 files").arg(m_session.filesFound));
}

void ScanWorker::runCarvingScan()
{
    emit statusMessage("🔬  Starting deep file carving scan...");
    LOG_INFO_CAT("WORKER", "Starting deep carving");

    CarvingEngine carver(m_disk);

    // Inject our own cancel/pause atomics so carver.cancel() is not needed —
    // the engine reads the same flags that ScanWorker::cancel() sets.
    carver.setControlFlags(&m_cancelled, &m_paused);

    int lastPct = -1;
    connect(&carver, &CarvingEngine::progress,
            this, [this, &lastPct](qint64 done, qint64 total) {
                int pct = total > 0 ? static_cast<int>(done * 100 / total) : 0;
                emit progress(pct, done, total);
                if (pct != lastPct) {
                    lastPct = pct;
                    emit statusMessage(QString("🔬  Carving: %1%  (%2 files found so far)")
                                           .arg(pct).arg(m_session.filesFound));
                }
            }, Qt::DirectConnection);

    RecoveryManager recovery(m_disk);
    connect(&recovery, &RecoveryManager::fileRecovered,
            this, [this](const QString& path, qint64 size) {
                emit fileFound(path, "Carved", size);
            }, Qt::DirectConnection);

    carver.startCarving(0, 0, [&](const CarvedFile& file) {
        if (m_cancelled.load()) return;
        if (!m_session.targetExtensions.isEmpty() &&
            !m_session.targetExtensions.contains(file.extension, Qt::CaseInsensitive))
            return;
        // Skip tiny files — likely false positives (< 512 bytes)
        if (file.size < 512) return;
        // Skip footer-less files over 10 MB — too risky without confirmed end
        if (!file.hasFooter && file.size > 10LL * 1024 * 1024) return;
        recovery.recoverCarved(file, m_session.outputDirectory + "/carved");
        m_session.filesFound++;
    });

    LOG_INFO_CAT("WORKER", QString("Carving done: %1 total files").arg(m_session.filesFound));
}
