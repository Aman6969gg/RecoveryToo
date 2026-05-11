#pragma once

#include <QObject>
#include <QVector>
#include <functional>
#include "Ext4Structures.h"
#include "SuperblockParser.h"
#include "GroupDescriptorParser.h"
#include "../disk/DiskManager.h"

// ─────────────────────────────────────────────────────────────────────────────
// InodeScanner — scans inode tables to find deleted files
//
// EXT4 deletion mechanics:
//   When a file is deleted:
//     1. i_links_count is set to 0
//     2. i_dtime is set to the deletion timestamp
//     3. The inode's blocks are freed in the block bitmap
//     4. The directory entry is zeroed (inode field = 0)
//   BUT: the inode itself is NOT zeroed immediately.
//   The data blocks are NOT overwritten until reallocated.
//
// Recovery strategy:
//   Scan every inode in every group's inode table.
//   An inode is a deleted file candidate if:
//     - i_dtime != 0 (deletion time set)
//     - i_links_count == 0
//     - i_mode indicates a regular file (S_IFREG)
//     - i_size_lo > 0 (non-empty file)
//
// Threading:
//   Each block group is scanned independently.
//   Groups are distributed across QThreadPool workers.
// ─────────────────────────────────────────────────────────────────────────────

struct RecoveredInode {
    uint32_t    inodeNumber;
    uint32_t    groupIndex;
    Ext4Inode   raw;

    // Derived
    uint64_t    fileSize;       // i_size_lo | (i_size_hi << 32)
    uint32_t    deletionTime;   // i_dtime (Unix timestamp)
    uint32_t    modTime;        // i_mtime
    uint16_t    mode;           // i_mode
    uint16_t    uid;
    uint16_t    gid;
    bool        isRegularFile;
    bool        isDirectory;
    bool        usesExtents;    // EXT4_EXTENTS_FL set

    // Block list (resolved from extent tree or direct blocks)
    QVector<uint64_t> dataBlocks;   // physical block numbers

    QString     guessedExtension;   // from first bytes of data
    QString     recoveryPath;       // where we'll write the recovered file
};

using InodeCallback = std::function<void(const RecoveredInode&)>;

class InodeScanner : public QObject
{
    Q_OBJECT

public:
    explicit InodeScanner(DiskManager* disk, QObject* parent = nullptr);

    // Inject external cancel flag so the parent worker's cancel() stops this scanner too
    void setCancelFlag(std::atomic<bool>* cancelled) { m_cancelled = cancelled; }

    void scanAllGroups(const ParsedSuperblock& sb,
                       const QVector<ParsedGroupDesc>& groups,
                       const InodeCallback& callback);

    QVector<RecoveredInode> scanGroup(const ParsedSuperblock& sb,
                                       const ParsedGroupDesc& group);

    QVector<uint64_t> resolveExtents(const Ext4Inode& inode,
                                      const ParsedSuperblock& sb);

signals:
    void progress(int groupsDone, int groupsTotal);
    void inodeFound(const RecoveredInode& inode);

private:
    RecoveredInode parseInode(const Ext4Inode& raw,
                               uint32_t inodeNumber,
                               uint32_t groupIndex,
                               const ParsedSuperblock& sb);

    QVector<uint64_t> resolveExtentNode(const uint8_t* data,
                                         int depth,
                                         const ParsedSuperblock& sb);

    QString guessExtension(DiskManager* disk,
                            const QVector<uint64_t>& blocks,
                            uint32_t blockSize);

    DiskManager*       m_disk;
    std::atomic<bool>* m_cancelled{nullptr};  // optional external cancel flag
};
