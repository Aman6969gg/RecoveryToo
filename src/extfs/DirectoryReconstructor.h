#pragma once
#include <QObject>
#include <QVector>
#include "../disk/DiskManager.h"
#include "SuperblockParser.h"
#include "InodeScanner.h"

class DirectoryReconstructor : public QObject {
    Q_OBJECT
public:
    explicit DirectoryReconstructor(DiskManager* disk, QObject* parent = nullptr);
    QStringList reconstructPaths(const QVector<RecoveredInode>& inodes,
                                  const ParsedSuperblock& sb);
private:
    DiskManager* m_disk;
};
