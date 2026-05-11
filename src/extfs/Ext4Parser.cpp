#include "Ext4Parser.h"
#include "Logger.h"

Ext4Parser::Ext4Parser(DiskManager* disk, QObject* parent)
    : QObject(parent)
    , m_disk(disk)
{
    m_inodeScanner = std::make_unique<InodeScanner>(disk, this);
    connect(m_inodeScanner.get(), &InodeScanner::progress,
            this, &Ext4Parser::scanProgress);
}

bool Ext4Parser::initialize(qint64 partitionOffset)
{
    m_partitionOffset = partitionOffset;
    m_initialized     = false;

    if (!m_disk->isOpen()) {
        LOG_ERROR_CAT("EXT4", "Disk not open");
        return false;
    }

    if (!parseSuperblock(partitionOffset))
        return false;

    if (!parseGroupDescriptors())
        return false;

    m_initialized = true;
    emit statusMessage(QString("EXT4 filesystem initialized: %1 groups, %2 inodes")
                           .arg(m_groups.size())
                           .arg(m_sb.totalInodes));
    return true;
}

bool Ext4Parser::parseSuperblock(qint64 partitionOffset)
{
    // Superblock is at byte 1024 from partition start
    const qint64 sbOffset = partitionOffset + 1024;
    QByteArray sbData = m_disk->readBytes(sbOffset, sizeof(Ext4Superblock));

    if (sbData.isEmpty()) {
        LOG_ERROR_CAT("EXT4", "Failed to read superblock");
        return false;
    }

    auto result = SuperblockParser::parse(sbData, partitionOffset);
    if (!result.has_value()) {
        LOG_WARN_CAT("EXT4", "Primary superblock invalid, trying backup...");

        // Try backup superblock at block group 1
        // For 4K blocks: group 1 starts at block 32768 (block 1 * 32768 blocks/group)
        // We try a few common locations
        const qint64 backupOffsets[] = {
            partitionOffset + 4096 * 1,      // 4K block, group 1
            partitionOffset + 1024 * 8193,   // 1K block, group 1
            partitionOffset + 2048 * 4097,   // 2K block, group 1
        };

        for (qint64 off : backupOffsets) {
            QByteArray backup = m_disk->readBytes(off, sizeof(Ext4Superblock));
            auto backupResult = SuperblockParser::parse(backup, partitionOffset);
            if (backupResult.has_value()) {
                m_sb = *backupResult;
                LOG_INFO_CAT("EXT4", QString("Using backup superblock at offset %1").arg(off));
                return true;
            }
        }

        LOG_ERROR_CAT("EXT4", "No valid superblock found");
        return false;
    }

    m_sb = *result;
    return true;
}

bool Ext4Parser::parseGroupDescriptors()
{
    // Group descriptor table starts at the block after the superblock
    // For 1K blocks: block 2 (offset 2048)
    // For 4K+ blocks: block 1 (offset = blockSize)
    qint64 gdtOffset;
    if (m_sb.blockSize == 1024)
        gdtOffset = m_partitionOffset + 2 * m_sb.blockSize;
    else
        gdtOffset = m_partitionOffset + m_sb.blockSize;

    const qint64 gdtSize = static_cast<qint64>(m_sb.groupCount) * m_sb.groupDescSize;
    QByteArray gdtData   = m_disk->readBytes(gdtOffset, gdtSize);

    if (gdtData.isEmpty()) {
        LOG_ERROR_CAT("EXT4", "Failed to read group descriptor table");
        return false;
    }

    m_groups = GroupDescriptorParser::parseAll(gdtData, m_sb);
    return !m_groups.isEmpty();
}

void Ext4Parser::scanDeletedFiles(const InodeCallback& callback)
{
    if (!m_initialized) {
        LOG_ERROR_CAT("EXT4", "Parser not initialized");
        return;
    }

    LOG_INFO_CAT("EXT4", QString("Starting deleted inode scan across %1 groups")
                     .arg(m_groups.size()));

    m_inodeScanner->scanAllGroups(m_sb, m_groups, callback);
}
