#pragma once

#include "Ext4Structures.h"
#include <QString>
#include <QByteArray>
#include <optional>

// ─────────────────────────────────────────────────────────────────────────────
// SuperblockParser — reads and validates the EXT4 superblock
//
// The superblock is always at byte offset 1024 from the start of the partition.
// Backup copies exist at the start of block groups 1, 3, 5, 7, 9...
// (powers of 3 and 5 for sparse_super, or every group for non-sparse).
//
// Validation:
//   1. Magic number check (0xEF53)
//   2. Block size sanity (1024, 2048, 4096, 8192, 16384, 65536)
//   3. Inode size sanity (128 or 256)
//   4. Checksum (if metadata_csum feature is set)
// ─────────────────────────────────────────────────────────────────────────────

struct ParsedSuperblock {
    Ext4Superblock raw;

    // Derived values (computed from raw fields)
    uint32_t blockSize;         // 1024 << s_log_block_size
    uint32_t inodeSize;         // s_inode_size
    uint32_t inodesPerGroup;    // s_inodes_per_group
    uint32_t blocksPerGroup;    // s_blocks_per_group
    uint64_t totalBlocks;       // s_blocks_count_lo | (s_blocks_count_hi << 32)
    uint64_t totalInodes;       // s_inodes_count
    uint32_t groupCount;        // ceil(totalBlocks / blocksPerGroup)
    uint32_t groupDescSize;     // 32 or 64 bytes
    bool     has64bit;          // EXT4_FEATURE_INCOMPAT_64BIT
    bool     hasExtents;        // EXT4_FEATURE_INCOMPAT_EXTENTS
    bool     hasFlexBg;         // EXT4_FEATURE_INCOMPAT_FLEX_BG
    bool     hasMetadataCsum;   // metadata_csum feature
    QString  uuid;              // formatted UUID string
    QString  volumeLabel;
    QString  lastMountPath;
    bool     isCleanlyUnmounted;
    bool     valid{false};
};

class SuperblockParser
{
public:
    // Parse superblock from raw bytes (must be >= 1024 bytes, starting at SB offset)
    static std::optional<ParsedSuperblock> parse(const QByteArray& data,
                                                  qint64 partitionOffset = 0);

    // Try to find a valid backup superblock in the given block group
    static std::optional<ParsedSuperblock> parseBackup(const QByteArray& groupData,
                                                        uint32_t blockSize);

    static QString formatUuid(const uint8_t uuid[16]);
    static bool    validateMagic(const Ext4Superblock& sb);
    static bool    validateBlockSize(const Ext4Superblock& sb);
};
