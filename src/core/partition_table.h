#ifndef PARTITION_TABLE_H_
#define PARTITION_TABLE_H_

// The partition table in a hard disk's first sector, the one BIOSes with the
// LBA48 patch and XBpartitioner use, and what is at the start of a partition. No
// XDK headers.

#include <stdint.h>
#include <string>

const int SECTOR_BYTES = 512;
const int TABLE_PARTITION_COUNT = 14;

struct TablePartition
{
    bool is_used;
    std::string name; // "XBOX SHELL C"
    uint64_t start;   // Both in sectors
    uint64_t sectors;
};

struct PartitionTable
{
    bool is_there;
    int version;
    TablePartition partitions[TABLE_PARTITION_COUNT]; // The first is partition 1
};

// From SECTOR_BYTES bytes
PartitionTable ReadPartitionTable(const unsigned char *sector);

// How large a FATX partition's clusters are, from its first sector. 0 if it
// isn't formatted.
uint32_t ReadFatxClusterBytes(const unsigned char *sector);

#endif // PARTITION_TABLE_H_
