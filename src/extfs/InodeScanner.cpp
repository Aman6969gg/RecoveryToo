#include "InodeScanner.h"
#include "Logger.h"

#include <QThreadPool>
#include <QtConcurrent>
#include <QFutureSynchronizer>
#include <cstring>

// ─────────────────────────────────────────────────────────────────────────────
// InodeScanner implementation
// ─────────────────────────────────────────────────────────────────────────────

InodeScanner::InodeScanner(DiskManager* disk, QObject* parent)
    : QObject(parent)
    , m_disk(disk)
{}

void InodeScanner::scanAllGroups(const ParsedSuperblock& sb,
                                  const QVector<ParsedGroupDesc>& groups,
                                  const InodeCallback& callback)
{
    const int total = groups.size();
    std::atomic<int> done{0};
    QMutex callbackMutex;
    QFutureSynchronizer<void> sync;

    for (const ParsedGroupDesc& group : groups) {
        // Check cancel flag before launching each group
        if (m_cancelled && m_cancelled->load()) break;

        auto future = QtConcurrent::run([this, &sb, group, &callback,
                                          &callbackMutex, &done, total]() {
            // Check again inside the thread
            if (m_cancelled && m_cancelled->load()) return;

            QVector<RecoveredInode> found = scanGroup(sb, group);

            {
                QMutexLocker lock(&callbackMutex);
                for (const RecoveredInode& inode : found) {
                    if (m_cancelled && m_cancelled->load()) break;
                    callback(inode);
                }
            }

            int d = ++done;
            emit progress(d, total);
        });
        sync.addFuture(future);
    }

    sync.waitForFinished();
    LOG_INFO_CAT("EXT4", QString("Inode scan complete: %1/%2 groups scanned")
                     .arg(done.load()).arg(total));
}

QVector<RecoveredInode> InodeScanner::scanGroup(const ParsedSuperblock& sb,
                                                  const ParsedGroupDesc& group)
{
    QVector<RecoveredInode> results;

    if (!m_disk->isOpen()) return results;

    const uint64_t inodeTableOffset = group.inodeTableBlock * sb.blockSize;
    const uint32_t inodeSize        = sb.inodeSize;
    const uint32_t inodesPerGroup   = sb.inodesPerGroup;

    // Read the entire inode table for this group in one shot
    const qint64 tableSize = static_cast<qint64>(inodesPerGroup) * inodeSize;
    QByteArray tableData   = m_disk->readBytes(
        static_cast<qint64>(inodeTableOffset), tableSize);

    if (tableData.isEmpty()) {
        LOG_WARN_CAT("EXT4", QString("Failed to read inode table for group %1")
                         .arg(group.groupIndex));
        return results;
    }

    for (uint32_t i = 0; i < inodesPerGroup; i++) {
        if (static_cast<qint64>(i * inodeSize + sizeof(Ext4Inode)) > tableData.size())
            break;

        Ext4Inode raw;
        std::memcpy(&raw,
                    tableData.constData() + i * inodeSize,
                    sizeof(Ext4Inode));

        // Skip empty inodes
        if (raw.i_mode == 0 && raw.i_dtime == 0)
            continue;

        // Deleted file criteria:
        //   - i_dtime != 0 (has a deletion timestamp)
        //   - i_links_count == 0 (no directory entries point to it)
        //   - Regular file (S_IFREG) or directory
        //   - Non-zero size
        bool isDeleted = (raw.i_dtime != 0 && raw.i_links_count == 0);
        bool isRegular = ((raw.i_mode & EXT4_IFMT) == EXT4_S_IFREG);
        bool isDir     = ((raw.i_mode & EXT4_IFMT) == EXT4_S_IFDIR);
        bool hasSize   = (raw.i_size_lo > 0 || raw.i_size_hi > 0);

        if (!isDeleted || (!isRegular && !isDir) || !hasSize)
            continue;

        // Global inode number = group * inodesPerGroup + local_index + 1
        uint32_t inodeNum = group.groupIndex * inodesPerGroup + i + 1;

        RecoveredInode ri = parseInode(raw, inodeNum, group.groupIndex, sb);
        results.append(ri);
    }

    if (!results.isEmpty()) {
        LOG_INFO_CAT("EXT4", QString("Group %1: found %2 deleted inodes")
                         .arg(group.groupIndex).arg(results.size()));
    }

    return results;
}

RecoveredInode InodeScanner::parseInode(const Ext4Inode& raw,
                                         uint32_t inodeNumber,
                                         uint32_t groupIndex,
                                         const ParsedSuperblock& sb)
{
    RecoveredInode ri;
    ri.raw         = raw;
    ri.inodeNumber = inodeNumber;
    ri.groupIndex  = groupIndex;
    ri.mode        = raw.i_mode;
    ri.uid         = raw.i_uid;
    ri.gid         = raw.i_gid;
    ri.deletionTime= raw.i_dtime;
    ri.modTime     = raw.i_mtime;
    ri.isRegularFile = ((raw.i_mode & EXT4_IFMT) == EXT4_S_IFREG);
    ri.isDirectory   = ((raw.i_mode & EXT4_IFMT) == EXT4_S_IFDIR);
    ri.usesExtents   = (raw.i_flags & EXT4_EXTENTS_FL) != 0;

    // File size: combine low and high 32-bit halves
    ri.fileSize = static_cast<uint64_t>(raw.i_size_lo)
                | (static_cast<uint64_t>(raw.i_size_hi) << 32);

    // Resolve data blocks
    if (ri.usesExtents) {
        ri.dataBlocks = resolveExtents(raw, sb);
    }
    // (Legacy indirect block resolution omitted for brevity — EXT4 always uses extents)

    // Guess file extension from first data block
    if (!ri.dataBlocks.isEmpty()) {
        ri.guessedExtension = guessExtension(m_disk, ri.dataBlocks, sb.blockSize);
    }

    return ri;
}

// ─────────────────────────────────────────────────────────────────────────────
// resolveExtents — walk the EXT4 extent tree
//
// The extent tree root is stored in i_block[0..59] (60 bytes).
// Layout:
//   [Ext4ExtentHeader][Ext4Extent or Ext4ExtentIdx ...]
//
// If eh_depth == 0: leaf node, entries are Ext4Extent (physical block ranges)
// If eh_depth > 0:  index node, entries are Ext4ExtentIdx (pointers to child nodes)
// ─────────────────────────────────────────────────────────────────────────────

QVector<uint64_t> InodeScanner::resolveExtents(const Ext4Inode& inode,
                                                const ParsedSuperblock& sb)
{
    return resolveExtentNode(inode.i_block, 0, sb);
}

QVector<uint64_t> InodeScanner::resolveExtentNode(const uint8_t* data,
                                                    int /*depth*/,
                                                    const ParsedSuperblock& sb)
{
    QVector<uint64_t> blocks;

    Ext4ExtentHeader hdr;
    std::memcpy(&hdr, data, sizeof(hdr));

    if (hdr.eh_magic != EXT4_EXT_MAGIC)
        return blocks;

    if (hdr.eh_depth == 0) {
        // Leaf node: entries are Ext4Extent
        for (int i = 0; i < hdr.eh_entries; i++) {
            Ext4Extent ext;
            std::memcpy(&ext,
                        data + sizeof(Ext4ExtentHeader) + i * sizeof(Ext4Extent),
                        sizeof(Ext4Extent));

            uint64_t physStart = (static_cast<uint64_t>(ext.ee_start_hi) << 32)
                               | ext.ee_start_lo;
            uint16_t len = ext.ee_len & 0x7FFF;  // bit 15 = unwritten flag

            for (uint16_t b = 0; b < len; b++)
                blocks.append(physStart + b);
        }
    } else {
        // Index node: recurse into child nodes
        for (int i = 0; i < hdr.eh_entries; i++) {
            Ext4ExtentIdx idx;
            std::memcpy(&idx,
                        data + sizeof(Ext4ExtentHeader) + i * sizeof(Ext4ExtentIdx),
                        sizeof(Ext4ExtentIdx));

            uint64_t childBlock = (static_cast<uint64_t>(idx.ei_leaf_hi) << 32)
                                | idx.ei_leaf_lo;

            QByteArray childData = m_disk->readBytes(
                static_cast<qint64>(childBlock * sb.blockSize),
                static_cast<qint64>(sb.blockSize));

            if (!childData.isEmpty()) {
                auto childBlocks = resolveExtentNode(
                    reinterpret_cast<const uint8_t*>(childData.constData()),
                    hdr.eh_depth - 1, sb);
                blocks.append(childBlocks);
            }
        }
    }

    return blocks;
}

// ─────────────────────────────────────────────────────────────────────────────
// guessExtension — read first 16 bytes of first data block and match signatures
// ─────────────────────────────────────────────────────────────────────────────

QString InodeScanner::guessExtension(DiskManager* disk,
                                      const QVector<uint64_t>& blocks,
                                      uint32_t blockSize)
{
    if (blocks.isEmpty() || !disk->isOpen())
        return "bin";

    QByteArray header = disk->readBytes(
        static_cast<qint64>(blocks.first() * blockSize), 16);

    if (header.size() < 4)
        return "bin";

    const auto* b = reinterpret_cast<const unsigned char*>(header.constData());

    // JPEG
    if (b[0] == 0xFF && b[1] == 0xD8 && b[2] == 0xFF)
        return "jpg";
    // PNG
    if (b[0] == 0x89 && b[1] == 0x50 && b[2] == 0x4E && b[3] == 0x47)
        return "png";
    // PDF
    if (b[0] == 0x25 && b[1] == 0x50 && b[2] == 0x44 && b[3] == 0x46)
        return "pdf";
    // ZIP / DOCX / XLSX / PPTX
    if (b[0] == 0x50 && b[1] == 0x4B && b[2] == 0x03 && b[3] == 0x04)
        return "zip";
    // ELF
    if (b[0] == 0x7F && b[1] == 0x45 && b[2] == 0x4C && b[3] == 0x46)
        return "elf";
    // MP4 / MOV (ftyp box)
    if (header.size() >= 8 && b[4] == 0x66 && b[5] == 0x74 && b[6] == 0x79 && b[7] == 0x70)
        return "mp4";
    // MKV (EBML)
    if (b[0] == 0x1A && b[1] == 0x45 && b[2] == 0xDF && b[3] == 0xA3)
        return "mkv";
    // MP3 (ID3 or sync)
    if ((b[0] == 0x49 && b[1] == 0x44 && b[2] == 0x33) ||
        (b[0] == 0xFF && (b[1] & 0xE0) == 0xE0))
        return "mp3";
    // RAR
    if (b[0] == 0x52 && b[1] == 0x61 && b[2] == 0x72 && b[3] == 0x21)
        return "rar";
    // 7z
    if (b[0] == 0x37 && b[1] == 0x7A && b[2] == 0xBC && b[3] == 0xAF)
        return "7z";

    return "bin";
}
