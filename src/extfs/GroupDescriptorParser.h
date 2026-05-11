#pragma once

#include "Ext4Structures.h"
#include "SuperblockParser.h"
#include <QVector>
#include <QByteArray>

// ─────────────────────────────────────────────────────────────────────────────
// GroupDescriptorParser — reads the block group descriptor table
//
// Location:
//   The group descriptor table immediately follows the superblock.
//   For 1K block size: starts at block 2 (byte 2048)
//   For 4K block size: starts at block 1 (byte 4096)
//
// Each entry describes one block group:
//   - Location of inode table
//   - Location of block/inode bitmaps
//   - Free block/inode counts
// ─────────────────────────────────────────────────────────────────────────────

struct ParsedGroupDesc {
    uint32_t groupIndex;
    uint64_t blockBitmapBlock;   // Physical block of block bitmap
    uint64_t inodeBitmapBlock;   // Physical block of inode bitmap
    uint64_t inodeTableBlock;    // Physical block of inode table start
    uint32_t freeBlocksCount;
    uint32_t freeInodesCount;
    uint32_t usedDirsCount;
    bool     valid{true};
};

class GroupDescriptorParser
{
public:
    // Parse all group descriptors from raw data
    // data: bytes starting at the group descriptor table block
    // sb: parsed superblock (needed for group count and desc size)
    static QVector<ParsedGroupDesc> parseAll(const QByteArray& data,
                                              const ParsedSuperblock& sb);

    static ParsedGroupDesc parseOne(const uint8_t* ptr,
                                     uint32_t groupIndex,
                                     uint32_t descSize,
                                     bool has64bit);
};
