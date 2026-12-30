#ifndef DISK_LAYOUT_H_
#define DISK_LAYOUT_H_

#include "partition_table.h"
#include <vector>

const int DISK_COUNT = 2;

// As the BIOS uses it
struct DiskPartition
{
    int number;
    char letter;             // 0 if the dashboard has none for it
    std::string name;        // In the table, empty without one
    unsigned long long start; // Both in sectors
    unsigned long long sectors;
    unsigned int cluster_bytes; // 0: not formatted
};

enum TableState
{
    TABLE_MISSING,  // The BIOS has a layout of its own
    TABLE_IN_USE,
    TABLE_NOT_USED  // The BIOS uses something else, until it starts again or for good
};

struct DiskLayout
{
    unsigned long long sectors; // 0 if it isn't known
    TableState table;
    int table_version;
    std::vector<DiskPartition> partitions; // None if there is no such disk
};

// The console's own hard disk is 0
DiskLayout ReadDiskLayout(int disk);

#endif // DISK_LAYOUT_H_
