#pragma once

#include <cstdint>

// ─────────────────────────────────────────────────────────────────────────────
// EXT4 on-disk structures — matches Linux kernel fs/ext4/ext4.h
//
// All fields are little-endian (x86 native, no byte-swap needed on Linux).
//
// Key concepts:
//   Block group: EXT4 divides the disk into fixed-size block groups.
//                Each group has its own inode table, block bitmap, inode bitmap.
//   Superblock:  Located at byte offset 1024 from the start of the partition.
//                Contains filesystem parameters (block size, inode count, etc.)
//   Inode:       128 or 256 bytes. Stores file metadata (size, timestamps,
//                block pointers). Inode 2 = root directory.
//   Extent tree: EXT4 uses extents (contiguous block ranges) instead of
//                indirect block pointers (EXT2/3).
// ─────────────────────────────────────────────────────────────────────────────

#pragma pack(push, 1)

// ─── Superblock (1024 bytes at offset 1024) ───────────────────────────────────
struct Ext4Superblock {
    uint32_t s_inodes_count;          // Total inode count
    uint32_t s_blocks_count_lo;       // Total block count (low 32 bits)
    uint32_t s_r_blocks_count_lo;     // Reserved block count
    uint32_t s_free_blocks_count_lo;  // Free block count
    uint32_t s_free_inodes_count;     // Free inode count
    uint32_t s_first_data_block;      // First data block (0 for 4K blocks)
    uint32_t s_log_block_size;        // Block size = 1024 << s_log_block_size
    uint32_t s_log_cluster_size;      // Cluster size (bigalloc)
    uint32_t s_blocks_per_group;      // Blocks per group
    uint32_t s_clusters_per_group;    // Clusters per group
    uint32_t s_inodes_per_group;      // Inodes per group
    uint32_t s_mtime;                 // Last mount time
    uint32_t s_wtime;                 // Last write time
    uint16_t s_mnt_count;             // Mount count since last fsck
    uint16_t s_max_mnt_count;         // Max mount count before fsck
    uint16_t s_magic;                 // Magic: 0xEF53
    uint16_t s_state;                 // Filesystem state
    uint16_t s_errors;                // Error behaviour
    uint16_t s_minor_rev_level;
    uint32_t s_lastcheck;
    uint32_t s_checkinterval;
    uint32_t s_creator_os;
    uint32_t s_rev_level;             // 0=original, 1=dynamic
    uint16_t s_def_resuid;
    uint16_t s_def_resgid;
    // EXT4 dynamic rev fields
    uint32_t s_first_ino;             // First non-reserved inode
    uint16_t s_inode_size;            // Inode size (128 or 256)
    uint16_t s_block_group_nr;        // Block group # of this superblock
    uint32_t s_feature_compat;
    uint32_t s_feature_incompat;
    uint32_t s_feature_ro_compat;
    uint8_t  s_uuid[16];              // 128-bit filesystem UUID
    char     s_volume_name[16];       // Volume label
    char     s_last_mounted[64];      // Last mount path
    uint32_t s_algorithm_usage_bitmap;
    uint8_t  s_prealloc_blocks;
    uint8_t  s_prealloc_dir_blocks;
    uint16_t s_reserved_gdt_blocks;
    uint8_t  s_journal_uuid[16];
    uint32_t s_journal_inum;          // Journal inode number
    uint32_t s_journal_dev;
    uint32_t s_last_orphan;
    uint32_t s_hash_seed[4];
    uint8_t  s_def_hash_version;
    uint8_t  s_jnl_backup_type;
    uint16_t s_desc_size;             // Group descriptor size (32 or 64)
    uint32_t s_default_mount_opts;
    uint32_t s_first_meta_bg;
    uint32_t s_mkfs_time;
    uint32_t s_jnl_blocks[17];
    // 64-bit fields (EXT4)
    uint32_t s_blocks_count_hi;
    uint32_t s_r_blocks_count_hi;
    uint32_t s_free_blocks_count_hi;
    uint16_t s_min_extra_isize;
    uint16_t s_want_extra_isize;
    uint32_t s_flags;
    uint16_t s_raid_stride;
    uint16_t s_mmp_update_interval;
    uint64_t s_mmp_block;
    uint32_t s_raid_stripe_width;
    uint8_t  s_log_groups_per_flex;
    uint8_t  s_checksum_type;
    uint16_t s_reserved_pad;
    uint64_t s_kbytes_written;
    uint32_t s_snapshot_inum;
    uint32_t s_snapshot_id;
    uint64_t s_snapshot_r_blocks_count;
    uint32_t s_snapshot_list;
    uint32_t s_error_count;
    uint32_t s_first_error_time;
    uint32_t s_first_error_ino;
    uint64_t s_first_error_block;
    uint8_t  s_first_error_func[32];
    uint32_t s_first_error_line;
    uint32_t s_last_error_time;
    uint32_t s_last_error_ino;
    uint32_t s_last_error_line;
    uint64_t s_last_error_block;
    uint8_t  s_last_error_func[32];
    uint8_t  s_mount_opts[64];
    uint32_t s_usr_quota_inum;
    uint32_t s_grp_quota_inum;
    uint32_t s_overhead_clusters;
    uint32_t s_backup_bgs[2];
    uint8_t  s_encrypt_algos[4];
    uint8_t  s_encrypt_pw_salt[16];
    uint32_t s_lpf_ino;
    uint32_t s_prj_quota_inum;
    uint32_t s_checksum_seed;
    uint8_t  s_wtime_hi;
    uint8_t  s_mtime_hi;
    uint8_t  s_mkfs_time_hi;
    uint8_t  s_lastcheck_hi;
    uint8_t  s_first_error_time_hi;
    uint8_t  s_last_error_time_hi;
    uint8_t  s_pad[2];
    uint16_t s_encoding;
    uint16_t s_encoding_flags;
    uint32_t s_reserved[95];
    uint32_t s_checksum;
};

static_assert(sizeof(Ext4Superblock) == 1024, "Ext4Superblock must be 1024 bytes");

// ─── Magic number ─────────────────────────────────────────────────────────────
static constexpr uint16_t EXT4_MAGIC = 0xEF53;

// ─── Feature flags ────────────────────────────────────────────────────────────
static constexpr uint32_t EXT4_FEATURE_INCOMPAT_EXTENTS    = 0x0040;
static constexpr uint32_t EXT4_FEATURE_INCOMPAT_64BIT      = 0x0080;
static constexpr uint32_t EXT4_FEATURE_INCOMPAT_FLEX_BG    = 0x0200;
static constexpr uint32_t EXT4_FEATURE_RO_COMPAT_LARGE_FILE= 0x0002;

// ─── Group Descriptor (32-byte, or 64-byte with 64BIT feature) ───────────────
struct Ext4GroupDesc {
    uint32_t bg_block_bitmap_lo;      // Block bitmap block
    uint32_t bg_inode_bitmap_lo;      // Inode bitmap block
    uint32_t bg_inode_table_lo;       // Inode table block
    uint16_t bg_free_blocks_count_lo;
    uint16_t bg_free_inodes_count_lo;
    uint16_t bg_used_dirs_count_lo;
    uint16_t bg_flags;
    uint32_t bg_exclude_bitmap_lo;
    uint16_t bg_block_bitmap_csum_lo;
    uint16_t bg_inode_bitmap_csum_lo;
    uint16_t bg_itable_unused_lo;
    uint16_t bg_checksum;
    // 64-bit extension (only present when s_desc_size == 64)
    uint32_t bg_block_bitmap_hi;
    uint32_t bg_inode_bitmap_hi;
    uint32_t bg_inode_table_hi;
    uint16_t bg_free_blocks_count_hi;
    uint16_t bg_free_inodes_count_hi;
    uint16_t bg_used_dirs_count_hi;
    uint16_t bg_itable_unused_hi;
    uint32_t bg_exclude_bitmap_hi;
    uint16_t bg_block_bitmap_csum_hi;
    uint16_t bg_inode_bitmap_csum_hi;
    uint32_t bg_reserved;
};

// ─── Inode (128 bytes base, up to 256 with extra_isize) ──────────────────────
struct Ext4Inode {
    uint16_t i_mode;          // File mode (type + permissions)
    uint16_t i_uid;           // Owner UID (low 16 bits)
    uint32_t i_size_lo;       // File size (low 32 bits)
    uint32_t i_atime;         // Access time
    uint32_t i_ctime;         // Inode change time
    uint32_t i_mtime;         // Modification time
    uint32_t i_dtime;         // Deletion time (non-zero = deleted)
    uint16_t i_gid;           // Group ID (low 16 bits)
    uint16_t i_links_count;   // Hard link count (0 = deleted)
    uint32_t i_blocks_lo;     // Block count (512-byte units, low 32 bits)
    uint32_t i_flags;         // Inode flags
    uint32_t i_osd1;          // OS-specific value 1
    uint8_t  i_block[60];     // Block map or extent tree root
    uint32_t i_generation;    // File version (NFS)
    uint32_t i_file_acl_lo;   // Extended attribute block
    uint32_t i_size_hi;       // File size (high 32 bits) — for large files
    uint32_t i_obso_faddr;    // Obsolete fragment address
    uint8_t  i_osd2[12];      // OS-specific value 2
    uint16_t i_extra_isize;   // Extra inode size beyond 128 bytes
    uint16_t i_checksum_hi;
    uint32_t i_ctime_extra;   // Extra change time (nanoseconds)
    uint32_t i_mtime_extra;
    uint32_t i_atime_extra;
    uint32_t i_crtime;        // File creation time
    uint32_t i_crtime_extra;
    uint32_t i_version_hi;
    uint32_t i_projid;
};

// ─── Inode mode bits ──────────────────────────────────────────────────────────
static constexpr uint16_t EXT4_S_IFREG  = 0x8000;  // Regular file
static constexpr uint16_t EXT4_S_IFDIR  = 0x4000;  // Directory
static constexpr uint16_t EXT4_S_IFLNK  = 0xA000;  // Symbolic link
static constexpr uint16_t EXT4_IFMT     = 0xF000;  // File type mask

// ─── Inode flags ──────────────────────────────────────────────────────────────
static constexpr uint32_t EXT4_EXTENTS_FL = 0x00080000;  // Uses extent tree

// ─── Extent tree structures ───────────────────────────────────────────────────
struct Ext4ExtentHeader {
    uint16_t eh_magic;      // 0xF30A
    uint16_t eh_entries;    // Number of valid entries
    uint16_t eh_max;        // Capacity of this node
    uint16_t eh_depth;      // 0 = leaf node
    uint32_t eh_generation;
};

static constexpr uint16_t EXT4_EXT_MAGIC = 0xF30A;

struct Ext4ExtentIdx {
    uint32_t ei_block;      // Logical block covered by this index
    uint32_t ei_leaf_lo;    // Physical block of child node (low 32 bits)
    uint16_t ei_leaf_hi;    // Physical block (high 16 bits)
    uint16_t ei_unused;
};

struct Ext4Extent {
    uint32_t ee_block;      // First logical block
    uint16_t ee_len;        // Number of blocks (bit 15 = unwritten)
    uint16_t ee_start_hi;   // Physical block (high 16 bits)
    uint32_t ee_start_lo;   // Physical block (low 32 bits)
};

// ─── Directory entry ──────────────────────────────────────────────────────────
struct Ext4DirEntry2 {
    uint32_t inode;         // Inode number
    uint16_t rec_len;       // Directory entry length
    uint8_t  name_len;      // Filename length
    uint8_t  file_type;     // File type (1=reg, 2=dir, 7=symlink)
    char     name[255];     // Filename (not null-terminated)
};

#pragma pack(pop)
