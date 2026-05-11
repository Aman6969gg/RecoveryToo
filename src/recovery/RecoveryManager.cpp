#include "RecoveryManager.h"
#include "HashVerifier.h"
#include "Logger.h"

#include <QFile>
#include <QDir>
#include <QThread>

RecoveryManager::RecoveryManager(DiskManager* disk, QObject* parent)
    : QObject(parent), m_disk(disk) {}

void RecoveryManager::startRecovery(ScanSession& session)
{
    session.status = ScanStatus::Running;
    emit recoveryStarted();
    LOG_INFO_CAT("RECOVERY", QString("Recovery started → %1").arg(session.outputDirectory));
}

void RecoveryManager::recoverInode(const RecoveredInode& inode,
                                    const QString& outputDir,
                                    const ParsedSuperblock& sb)
{
    if (m_cancelled.load()) return;
    while (m_paused.load() && !m_cancelled.load())
        QThread::msleep(50);

    QDir().mkpath(outputDir);

    const QString filename = QString("%1/inode_%2.%3")
                                 .arg(outputDir)
                                 .arg(inode.inodeNumber)
                                 .arg(inode.guessedExtension);

    if (!writeInodeData(inode, filename, sb)) {
        emit errorOccurred(QString("Failed to recover inode %1").arg(inode.inodeNumber));
        return;
    }

    // SHA256 hash for forensic chain of custody
    QString hash = HashVerifier::sha256File(filename);
    LOG_FORENSIC(QString("Recovered: %1 | SHA256: %2 | Size: %3")
                     .arg(filename, hash).arg(inode.fileSize));

    emit fileRecovered(filename, static_cast<qint64>(inode.fileSize));
}

void RecoveryManager::recoverCarved(const CarvedFile& file, const QString& outputDir)
{
    if (m_cancelled.load()) return;
    while (m_paused.load() && !m_cancelled.load())
        QThread::msleep(50);

    QDir().mkpath(outputDir);

    const QString filename = QString("%1/carved_%2.%3")
                                 .arg(outputDir)
                                 .arg(file.startOffset)
                                 .arg(file.extension);

    QFile out(filename);
    if (!out.open(QIODevice::WriteOnly)) {
        emit errorOccurred(QString("Cannot write %1").arg(filename));
        return;
    }

    constexpr qint64 chunk = 1024 * 1024;
    qint64 remaining = file.size;
    qint64 pos       = file.startOffset;

    while (remaining > 0 && !m_cancelled.load()) {
        qint64 toRead = qMin(chunk, remaining);
        QByteArray data = m_disk->readBytes(pos, toRead);
        if (data.isEmpty()) break;
        out.write(data);
        pos       += data.size();
        remaining -= data.size();
    }
    out.close();

    QString hash = HashVerifier::sha256File(filename);
    LOG_FORENSIC(QString("Carved: %1 | SHA256: %2 | Size: %3")
                     .arg(filename, hash).arg(file.size));

    emit fileRecovered(filename, file.size);
}

bool RecoveryManager::writeInodeData(const RecoveredInode& inode,
                                      const QString& outputPath,
                                      const ParsedSuperblock& sb)
{
    QFile out(outputPath);
    if (!out.open(QIODevice::WriteOnly))
        return false;

    qint64 remaining = static_cast<qint64>(inode.fileSize);

    for (uint64_t blockNum : inode.dataBlocks) {
        if (remaining <= 0 || m_cancelled.load()) break;

        qint64 toRead = qMin(static_cast<qint64>(sb.blockSize), remaining);
        QByteArray data = m_disk->readBytes(
            static_cast<qint64>(blockNum * sb.blockSize), toRead);

        if (data.isEmpty()) break;
        out.write(data);
        remaining -= data.size();
    }

    out.close();
    return true;
}

void RecoveryManager::pause()  { m_paused.store(true);  }
void RecoveryManager::resume() { m_paused.store(false); }
void RecoveryManager::cancel() { m_cancelled.store(true); }
