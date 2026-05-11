#include "SuperblockParser.h"
#include "Logger.h"

#include <cstring>
#include <cmath>

// ─────────────────────────────────────────────────────────────────────────────
// SuperblockParser implementation
// ─────────────────────────────────────────────────────────────────────────────

std::optional<ParsedSuperblock> SuperblockParser::parse(const QByteArray& data,
                                                         qint64 partitionOffset)
{
    Q_UNUSED(partitionOffset)

    // Superblock is at byte 1024 within the partition.
    // The caller should pass data starting at offset 0 of the partition,
    // or data starting at offset 1024 (at least 1024 bytes).
    if (data.size() < static_cast<int>(sizeof(Ext4Superblock))) {
        LOG_WARN_CAT("EXT4", "Superblock data too small");
        return std::nullopt;
    }

    ParsedSuperblock result;
    std::memcpy(&result.raw, data.constData(), sizeof(Ext4Superblock));

    if (!validateMagic(result.raw)) {
        LOG_WARN_CAT("EXT4", QString("Invalid EXT4 magic: 0x%1")
                         .arg(result.raw.s_magic, 4, 16, QChar('0')));
        return std::nullopt;
    }

    if (!validateBlockSize(result.raw)) {
        LOG_WARN_CAT("EXT4", "Invalid block size in superblock");
        return std::nullopt;
    }

    // ── Derive computed fields ────────────────────────────────────────────────
    result.blockSize      = 1024u << result.raw.s_log_block_size;
    result.inodeSize      = result.raw.s_inode_size;
    result.inodesPerGroup = result.raw.s_inodes_per_group;
    result.blocksPerGroup = result.raw.s_blocks_per_group;

    // 64-bit block count
    result.has64bit = (result.raw.s_feature_incompat & EXT4_FEATURE_INCOMPAT_64BIT) != 0;
    if (result.has64bit) {
        result.totalBlocks = (static_cast<uint64_t>(result.raw.s_blocks_count_hi) << 32)
                           | result.raw.s_blocks_count_lo;
    } else {
        result.totalBlocks = result.raw.s_blocks_count_lo;
    }

    result.totalInodes = result.raw.s_inodes_count;

    // Number of block groups
    if (result.blocksPerGroup > 0) {
        result.groupCount = static_cast<uint32_t>(
            (result.totalBlocks + result.blocksPerGroup - 1) / result.blocksPerGroup);
    }

    // Group descriptor size: 64 bytes if 64BIT feature, else 32
    result.groupDescSize = result.has64bit ? 64 : 32;
    if (result.raw.s_desc_size > 0)
        result.groupDescSize = result.raw.s_desc_size;

    result.hasExtents     = (result.raw.s_feature_incompat & EXT4_FEATURE_INCOMPAT_EXTENTS) != 0;
    result.hasFlexBg      = (result.raw.s_feature_incompat & EXT4_FEATURE_INCOMPAT_FLEX_BG) != 0;
    result.hasMetadataCsum= (result.raw.s_feature_ro_compat & 0x0400) != 0;

    result.uuid        = formatUuid(result.raw.s_uuid);
    result.volumeLabel = QString::fromLatin1(result.raw.s_volume_name,
                                              strnlen(result.raw.s_volume_name, 16));
    result.lastMountPath = QString::fromLatin1(result.raw.s_last_mounted,
                                                strnlen(result.raw.s_last_mounted, 64));

    // State: 1 = cleanly unmounted, 2 = errors detected
    result.isCleanlyUnmounted = (result.raw.s_state == 1);

    result.valid = true;

    LOG_INFO_CAT("EXT4", QString("Superblock OK — UUID=%1, Label='%2', "
                                  "BlockSize=%3, Groups=%4, Inodes=%5")
                     .arg(result.uuid, result.volumeLabel)
                     .arg(result.blockSize)
                     .arg(result.groupCount)
                     .arg(result.totalInodes));

    return result;
}

std::optional<ParsedSuperblock> SuperblockParser::parseBackup(const QByteArray& groupData,
                                                               uint32_t blockSize)
{
    // In a backup block group, the superblock is at the very start of the group
    // (offset 0 within the group data), not at offset 1024.
    if (groupData.size() < static_cast<int>(sizeof(Ext4Superblock)))
        return std::nullopt;

    Q_UNUSED(blockSize)
    return parse(groupData);
}

bool SuperblockParser::validateMagic(const Ext4Superblock& sb)
{
    return sb.s_magic == EXT4_MAGIC;
}

bool SuperblockParser::validateBlockSize(const Ext4Superblock& sb)
{
    uint32_t bs = 1024u << sb.s_log_block_size;
    return (bs == 1024 || bs == 2048 || bs == 4096 ||
            bs == 8192 || bs == 16384 || bs == 65536);
}

QString SuperblockParser::formatUuid(const uint8_t uuid[16])
{
    return QString("%1%2%3%4-%5%6-%7%8-%9%10-%11%12%13%14%15%16")
        .arg(uuid[0],  2, 16, QChar('0'))
        .arg(uuid[1],  2, 16, QChar('0'))
        .arg(uuid[2],  2, 16, QChar('0'))
        .arg(uuid[3],  2, 16, QChar('0'))
        .arg(uuid[4],  2, 16, QChar('0'))
        .arg(uuid[5],  2, 16, QChar('0'))
        .arg(uuid[6],  2, 16, QChar('0'))
        .arg(uuid[7],  2, 16, QChar('0'))
        .arg(uuid[8],  2, 16, QChar('0'))
        .arg(uuid[9],  2, 16, QChar('0'))
        .arg(uuid[10], 2, 16, QChar('0'))
        .arg(uuid[11], 2, 16, QChar('0'))
        .arg(uuid[12], 2, 16, QChar('0'))
        .arg(uuid[13], 2, 16, QChar('0'))
        .arg(uuid[14], 2, 16, QChar('0'))
        .arg(uuid[15], 2, 16, QChar('0'));
}
