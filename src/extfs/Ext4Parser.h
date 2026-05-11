#pragma once

#include <QObject>
#include <QVector>
#include <memory>
#include "SuperblockParser.h"
#include "GroupDescriptorParser.h"
#include "InodeScanner.h"
#include "../disk/DiskManager.h"

// ─────────────────────────────────────────────────────────────────────────────
// Ext4Parser — top-level EXT4 filesystem analysis coordinator
//
// Orchestrates:
//   1. Superblock parsing (with backup fallback)
//   2. Group descriptor table parsing
//   3. Inode table scanning for deleted files
//   4. Directory reconstruction
//   5. Journal analysis (optional)
// ─────────────────────────────────────────────────────────────────────────────

class Ext4Parser : public QObject
{
    Q_OBJECT

public:
    explicit Ext4Parser(DiskManager* disk, QObject* parent = nullptr);

    // Returns true if a valid EXT4 superblock was found
    bool initialize(qint64 partitionOffset = 0);

    // Run full deleted inode scan
    void scanDeletedFiles(const InodeCallback& callback);

    // Inject external cancel flag — forwarded to InodeScanner
    void setCancelFlag(std::atomic<bool>* cancelled) {
        if (m_inodeScanner) m_inodeScanner->setCancelFlag(cancelled);
    }

    const ParsedSuperblock&          superblock()   const { return m_sb; }
    const QVector<ParsedGroupDesc>&  groups()       const { return m_groups; }
    bool                             isInitialized()const { return m_initialized; }

signals:
    void scanProgress(int done, int total);
    void statusMessage(const QString& msg);

private:
    bool parseSuperblock(qint64 partitionOffset);
    bool parseGroupDescriptors();

    DiskManager*             m_disk;
    ParsedSuperblock         m_sb;
    QVector<ParsedGroupDesc> m_groups;
    std::unique_ptr<InodeScanner> m_inodeScanner;
    qint64                   m_partitionOffset{0};
    bool                     m_initialized{false};
};
