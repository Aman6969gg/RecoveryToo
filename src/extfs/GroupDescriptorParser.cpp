#include "GroupDescriptorParser.h"
#include "Logger.h"
#include <cstring>

QVector<ParsedGroupDesc> GroupDescriptorParser::parseAll(const QByteArray& data,
                                                          const ParsedSuperblock& sb)
{
    QVector<ParsedGroupDesc> groups;
    groups.reserve(static_cast<int>(sb.groupCount));

    const uint32_t descSize = sb.groupDescSize;
    const int      needed   = static_cast<int>(sb.groupCount * descSize);

    if (data.size() < needed) {
        LOG_WARN_CAT("EXT4", QString("Group descriptor data too small: have %1, need %2")
                         .arg(data.size()).arg(needed));
    }

    const int available = qMin(data.size(), needed);
    const int count     = available / static_cast<int>(descSize);

    for (int i = 0; i < count; i++) {
        const uint8_t* ptr = reinterpret_cast<const uint8_t*>(
            data.constData() + i * descSize);
        groups.append(parseOne(ptr, static_cast<uint32_t>(i), descSize, sb.has64bit));
    }

    LOG_INFO_CAT("EXT4", QString("Parsed %1 group descriptors").arg(groups.size()));
    return groups;
}

ParsedGroupDesc GroupDescriptorParser::parseOne(const uint8_t* ptr,
                                                 uint32_t groupIndex,
                                                 uint32_t descSize,
                                                 bool has64bit)
{
    ParsedGroupDesc g;
    g.groupIndex = groupIndex;

    Ext4GroupDesc raw;
    std::memcpy(&raw, ptr, qMin(descSize, static_cast<uint32_t>(sizeof(Ext4GroupDesc))));

    // Block bitmap location
    g.blockBitmapBlock = raw.bg_block_bitmap_lo;
    g.inodeBitmapBlock = raw.bg_inode_bitmap_lo;
    g.inodeTableBlock  = raw.bg_inode_table_lo;

    // Extend to 64-bit if the feature is enabled and descriptor is 64 bytes
    if (has64bit && descSize >= 64) {
        g.blockBitmapBlock |= (static_cast<uint64_t>(raw.bg_block_bitmap_hi) << 32);
        g.inodeBitmapBlock |= (static_cast<uint64_t>(raw.bg_inode_bitmap_hi) << 32);
        g.inodeTableBlock  |= (static_cast<uint64_t>(raw.bg_inode_table_hi)  << 32);
    }

    g.freeBlocksCount = raw.bg_free_blocks_count_lo;
    g.freeInodesCount = raw.bg_free_inodes_count_lo;
    g.usedDirsCount   = raw.bg_used_dirs_count_lo;

    if (has64bit && descSize >= 64) {
        g.freeBlocksCount |= (static_cast<uint32_t>(raw.bg_free_blocks_count_hi) << 16);
        g.freeInodesCount |= (static_cast<uint32_t>(raw.bg_free_inodes_count_hi) << 16);
    }

    return g;
}
