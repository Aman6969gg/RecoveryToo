#pragma once
#include <QObject>
#include <QString>
#include "../extfs/InodeScanner.h"
#include "../disk/DiskManager.h"

class FileRebuilder : public QObject {
    Q_OBJECT
public:
    explicit FileRebuilder(DiskManager* disk, QObject* parent = nullptr);
    bool rebuild(const RecoveredInode& inode, const QString& outputPath,
                 const ParsedSuperblock& sb);
private:
    DiskManager* m_disk;
};
