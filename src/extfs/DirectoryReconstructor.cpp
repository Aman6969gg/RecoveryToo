#include "DirectoryReconstructor.h"
#include "Logger.h"

DirectoryReconstructor::DirectoryReconstructor(DiskManager* disk, QObject* parent)
    : QObject(parent), m_disk(disk) {}

QStringList DirectoryReconstructor::reconstructPaths(const QVector<RecoveredInode>& inodes,
                                                       const ParsedSuperblock& sb)
{
    Q_UNUSED(sb)
    QStringList paths;
    // Full directory tree reconstruction is a Phase 8 feature.
    // For now, assign flat paths based on inode number and guessed extension.
    for (const RecoveredInode& inode : inodes) {
        paths.append(QString("recovered/inode_%1.%2")
                         .arg(inode.inodeNumber)
                         .arg(inode.guessedExtension));
    }
    LOG_INFO_CAT("DIRRECON", QString("Assigned %1 recovery paths").arg(paths.size()));
    return paths;
}
