#include "partition_table.h"
#include "text_utils.h"
#include <string.h>

static const char TABLE_MAGIC[] = "****PARTINFO****";
static const int MAGIC_BYTES = 16;
static const int VERSION_OFFSET = 0x10;
static const int ENTRIES_OFFSET = 0x30;
static const int ENTRY_BYTES = 0x20;
static const int NAME_BYTES = 16;
static const uint32_t FLAG_USED = 0x80000000;
static const uint32_t LARGEST_CLUSTER = 1024 * 1024;

static uint32_t read_number(const unsigned char *data, int bytes)
{
    uint32_t number = 0;
    for (int i = bytes - 1; i >= 0; i--)
    {
        number = (number << 8) | data[i];
    }
    return number;
}

// Version 0 has no high bits: what is in their place means nothing
static uint64_t read_lba(const unsigned char *low, const unsigned char *high, int version)
{
    const uint64_t high_bits = (version == 0) ? 0 : read_number(high, 2);
    return (high_bits << 32) | read_number(low, 4);
}

PartitionTable ReadPartitionTable(const unsigned char *sector)
{
    PartitionTable table;
    table.is_there = memcmp(sector, TABLE_MAGIC, MAGIC_BYTES) == 0;
    table.version = table.is_there ? sector[VERSION_OFFSET] : 0;
    for (int i = 0; i < TABLE_PARTITION_COUNT; i++)
    {
        const unsigned char *entry = sector + ENTRIES_OFFSET + i * ENTRY_BYTES;
        const unsigned char *numbers = entry + NAME_BYTES;
        const std::string name((const char *)entry, NAME_BYTES);
        TablePartition &partition = table.partitions[i];
        partition.is_used = table.is_there && (read_number(numbers, 4) & FLAG_USED) != 0;
        partition.name = partition.is_used ? Trim(name.substr(0, name.find('\0'))) : "";
        partition.start = partition.is_used ? read_lba(numbers + 4, numbers + 12, table.version) : 0;
        partition.sectors = partition.is_used ? read_lba(numbers + 8, numbers + 14, table.version) : 0;
    }
    return table;
}

uint32_t ReadFatxClusterBytes(const unsigned char *sector)
{
    const uint32_t sectors = read_number(sector + 8, 4);
    const bool is_power_of_two = sectors != 0 && (sectors & (sectors - 1)) == 0;
    const bool is_fatx = memcmp(sector, "FATX", 4) == 0 && is_power_of_two && sectors <= LARGEST_CLUSTER / SECTOR_BYTES;
    return is_fatx ? sectors * SECTOR_BYTES : 0;
}
