#include "FileRebuilder.h"
#include "Logger.h"
#include <QFile>

FileRebuilder::FileRebuilder(DiskManager* disk, QObject* parent)
    : QObject(parent), m_disk(disk) {}

bool FileRebuilder::rebuild(const RecoveredInode& inode,
                             const QString& outputPath,
                             const ParsedSuperblock& sb)
{
    QFile out(outputPath);
    if (!out.open(QIODevice::WriteOnly)) {
        LOG_ERROR_CAT("REBUILD", QString("Cannot open output: %1").arg(outputPath));
        return false;
    }

    qint64 remaining = static_cast<qint64>(inode.fileSize);
    for (uint64_t block : inode.dataBlocks) {
        if (remaining <= 0) break;
        qint64 toRead = qMin(static_cast<qint64>(sb.blockSize), remaining);
        QByteArray data = m_disk->readBytes(
            static_cast<qint64>(block * sb.blockSize), toRead);
        if (data.isEmpty()) break;
        out.write(data);
        remaining -= data.size();
    }
    out.close();
    return true;
}
