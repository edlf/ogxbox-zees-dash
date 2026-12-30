#include "disk_layout.h"
#include "drives.h"
#include "raw_device.h"
#include "text_utils.h"
#include <string.h>

static std::string partition_device(int disk, int number)
{
    return FormatText("\\Device\\Harddisk%d\\Partition%d", disk, number);
}

// False if the BIOS doesn't have it
static bool read_partition(int disk, int number, DiskPartition &partition)
{
    RawDevice device;
    const std::string path = partition_device(disk, number);
    if (!device.Open(path))
    {
        return false;
    }
    const DiskRange range = device.Range();
    unsigned char sector[SECTOR_BYTES];
    memset(sector, 0, sizeof(sector));
    device.Read(0, sector, sizeof(sector));
    partition.number = number;
    partition.letter = Drives::LetterOf(path);
    partition.start = range.start / SECTOR_BYTES;
    partition.sectors = range.length / SECTOR_BYTES;
    partition.cluster_bytes = ReadFatxClusterBytes(sector);
    return partition.sectors > 0;
}

static PartitionTable read_table(int disk, DiskLayout &layout)
{
    RawDevice device; // Partition 0 is the whole disk
    unsigned char sector[SECTOR_BYTES];
    memset(sector, 0, sizeof(sector));
    if (device.Open(partition_device(disk, 0)))
    {
        layout.sectors = device.DiskSectors();
        device.Read(0, sector, sizeof(sector));
    }
    return ReadPartitionTable(sector);
}

static bool is_same(const TablePartition &written, const DiskPartition *used)
{
    if (used == NULL || !written.is_used)
    {
        return used == NULL && !written.is_used;
    }
    return written.start == used->start && written.sectors == used->sectors;
}

DiskLayout ReadDiskLayout(int disk)
{
    DiskLayout layout;
    layout.sectors = 0;
    const PartitionTable table = read_table(disk, layout);
    layout.table_version = table.version;
    layout.table = table.is_there ? TABLE_IN_USE : TABLE_MISSING;
    for (int i = 0; i < TABLE_PARTITION_COUNT; i++)
    {
        DiskPartition partition;
        const bool is_there = read_partition(disk, i + 1, partition);
        if (table.is_there && !is_same(table.partitions[i], is_there ? &partition : NULL))
        {
            layout.table = TABLE_NOT_USED;
        }
        if (is_there)
        {
            partition.name = table.partitions[i].name;
            layout.partitions.push_back(partition);
        }
    }
    return layout;
}
