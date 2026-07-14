#ifndef CFS_HPP
#define CFS_HPP

#include <cstdint>

// ============================================================
// Cataclysm File System
// Version 1
// ============================================================

// Sector size
constexpr uint32_t CFS_SECTOR_SIZE = 512;

// Filesystem layout
constexpr uint32_t CFS_SUPERBLOCK_SECTOR = 32;
constexpr uint32_t CFS_ROOT_DIRECTORY_SECTOR = 33;

// First free sector after formatting
constexpr uint32_t CFS_FIRST_FREE_SECTOR = 37;

// Version
constexpr uint16_t CFS_VERSION = 1;

// Signature (end of superblock)
constexpr uint16_t CFS_SIGNATURE = 0xAA55;

// Limits
constexpr uint32_t CFS_MAX_FILENAME = 32;
constexpr uint32_t CFS_MAX_EXTENSION = 8;
constexpr uint32_t CFS_DIRECTORY_ENTRIES = 8;

// Attributes
enum CFSAttributes : uint8_t
{
    CFS_FILE      = 0x01,
    CFS_DIRECTORY = 0x02,
    CFS_SYSTEM    = 0x04,
    CFS_HIDDEN    = 0x08
};

#pragma pack(push,1)

// ============================================================
// Superblock
// ============================================================

struct CFSSuperblock
{
    char magic[4];                  // "CFS1"

    uint16_t version;
    uint16_t bytesPerSector;

    uint32_t totalSectors;

    uint32_t rootDirectorySector;

    uint32_t firstFreeSector;

    char message[64];

    uint8_t reserved[426];

    uint16_t signature;
};

static_assert(sizeof(CFSSuperblock) == 512);

// ============================================================
// Directory Entry
// ============================================================

struct CFSDirectoryEntry
{
    char name[CFS_MAX_FILENAME];
    char extension[CFS_MAX_EXTENSION];

    uint8_t attributes;
    uint8_t reserved[3];

    uint32_t firstSector;
    uint32_t sectorCount;   // <-- add this
    uint32_t fileSize;

    uint8_t unused[8];
};

static_assert(sizeof(CFSDirectoryEntry) == 64);

// ============================================================
// One directory = one sector
// ============================================================

struct CFSDirectory
{
    CFSDirectoryEntry entries[CFS_DIRECTORY_ENTRIES];
};

static_assert(sizeof(CFSDirectory) == 512);

#pragma pack(pop)

#endif