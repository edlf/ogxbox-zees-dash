#include "udf_volume.h"
#include "little_endian.h"
#include <string.h>

static const unsigned int FIRST_MARK = 16;
static const unsigned int MARKS_MAX = 32;
static const size_t MARK_SIZE = 5;

static const unsigned int ANCHOR_SECTOR = 256;
static const unsigned int ANCHOR_SECTOR_OPEN = 512; // Of a disc that can still be written to
static const size_t ANCHOR_MAIN = 16;
static const size_t ANCHOR_RESERVE = 24;

static const unsigned int DESCRIPTORS_MAX = 256;
static const size_t DESCRIPTOR_SEQUENCE = 16;
static const size_t POINTER_NEXT = 20;

static const size_t PARTITION_NUMBER = 22;
static const size_t PARTITION_START = 188;

static const size_t VOLUME_BLOCK_SIZE = 212;
static const size_t VOLUME_FILE_SET = 248;
static const size_t VOLUME_MAPS_SIZE = 264;
static const size_t VOLUME_MAP_COUNT = 268;
static const size_t VOLUME_MAPS = 440;

static const unsigned char MAP_PLAIN = 1;
static const size_t MAP_PLAIN_SIZE = 6;
static const size_t MAP_PLAIN_NUMBER = 4;
static const size_t MAP_OTHER_SIZE = 64;
static const size_t MAP_OTHER_NAME = 5;
static const size_t MAP_OTHER_NUMBER = 38;
static const size_t MAP_PACKET_BLOCKS = 40;
static const size_t MAP_TABLE_COUNT = 42;
static const size_t MAP_TABLES = 48;
static const size_t MAP_TABLES_MAX = 4;
static const size_t MAP_METADATA = 40;
static const size_t MAP_METADATA_COPY = 44;

static const size_t SPARING_NAME = 17;
static const size_t SPARING_COUNT = 48;
static const size_t SPARING_ENTRIES = 56;
static const size_t SPARING_ENTRY_SIZE = 8;
static const unsigned int SPARING_UNUSED = 0xFFFFFFF0; // From there on

static const char OLD_TABLE_NAME[] = "*UDF Virtual Alloc Tbl";
static const size_t OLD_TABLE_END_SIZE = 36; // Its name and where the one before it is

static const size_t FILE_SET_ROOT = 400;

// A name in a folder
static const size_t NAME_FLAGS = 18;
static const size_t NAME_SIZE = 19;
static const size_t NAME_FILE = 20;
static const size_t NAME_EXTRA_SIZE = 36;
static const size_t NAME_EXTRA = 38;
static const unsigned char NAME_IS_FOLDER = 2;
static const unsigned char NAME_IS_DELETED = 4;
static const unsigned char NAME_IS_PARENT = 8;
static const unsigned char NAME_IN_WIDE_CHARACTERS = 16; // 8 is Latin-1

static bool has_name(const unsigned char *bytes, const char *name)
{
    return memcmp(bytes, name, strlen(name)) == 0;
}

UdfVolume::UdfVolume(SectorReader &reader) : m_reader(reader), m_files(reader)
{
    memset(&m_root.modified, 0, sizeof(m_root.modified));
    m_root.is_folder = true;
    m_root.size = 0;
    m_root.block = 0;
    m_root.partition = 0;
}

bool UdfVolume::OpenFormat()
{
    return HasUdfMark() && ReadVolume() && ReadPartitions() && ReadRoot();
}

// The disc's formats are listed one per sector
bool UdfVolume::HasUdfMark()
{
    static const char *const others[] = {"BEA01", "CD001", "CDW02", "BOOT2"};
    unsigned char data[DISC_SECTOR_SIZE];
    for (unsigned int i = 0; i < MARKS_MAX && m_reader.ReadSector(FIRST_MARK + i, data); i++)
    {
        const std::string mark((const char *)data + 1, MARK_SIZE);
        if (mark == "NSR02" || mark == "NSR03")
        {
            return true;
        }
        bool is_other = false;
        for (size_t j = 0; j < sizeof(others) / sizeof(others[0]); j++)
        {
            is_other = is_other || mark == others[j];
        }
        if (!is_other)
        {
            return false;
        }
    }
    return false;
}

bool UdfVolume::ReadVolume()
{
    const unsigned int count = m_reader.SectorCount();
    if (ReadAnchor(ANCHOR_SECTOR) || ReadAnchor(ANCHOR_SECTOR_OPEN))
    {
        return true;
    }
    return count > ANCHOR_SECTOR && (ReadAnchor(count - 1) || ReadAnchor(count - 1 - ANCHOR_SECTOR));
}

bool UdfVolume::ReadAnchor(unsigned int sector)
{
    unsigned char data[DISC_SECTOR_SIZE];
    return m_reader.ReadSector(sector, data) && ReadUdfTag(data) == UDF_TAG_ANCHOR &&
           (ReadDescriptors(data + ANCHOR_MAIN) || ReadDescriptors(data + ANCHOR_RESERVE));
}

// extent: their size in bytes and first sector
bool UdfVolume::ReadDescriptors(const unsigned char *extent)
{
    unsigned char data[DISC_SECTOR_SIZE];
    unsigned int left = ReadLittle32(extent) / DISC_SECTOR_SIZE;
    unsigned int sector = ReadLittle32(extent + 4);
    m_logical_volume.clear();
    m_partitions.clear();
    for (unsigned int i = 0; i < DESCRIPTORS_MAX && left > 0 && m_reader.ReadSector(sector, data); i++)
    {
        const unsigned int tag = ReadUdfTag(data);
        if (tag == 0 || tag == UDF_TAG_TERMINATOR)
        {
            break;
        }
        KeepDescriptor(data);
        const bool continues = tag == UDF_TAG_POINTER;
        left = continues ? ReadLittle32(data + POINTER_NEXT) / DISC_SECTOR_SIZE : left - 1;
        sector = continues ? ReadLittle32(data + POINTER_NEXT + 4) : sector + 1;
    }
    return !m_logical_volume.empty() && !m_partitions.empty();
}

// The one with the highest number counts if there are several
void UdfVolume::KeepDescriptor(const unsigned char *data)
{
    const unsigned int tag = ReadUdfTag(data);
    if (tag != UDF_TAG_PARTITION && tag != UDF_TAG_LOGICAL_VOLUME)
    {
        return;
    }
    Descriptor &kept = (tag == UDF_TAG_PARTITION) ? m_partitions[ReadLittle16(data + PARTITION_NUMBER)] : m_logical_volume;
    if (kept.empty() || ReadLittle32(data + DESCRIPTOR_SEQUENCE) >= ReadLittle32(&kept[DESCRIPTOR_SEQUENCE]))
    {
        kept.assign(data, data + DISC_SECTOR_SIZE);
    }
}

bool UdfVolume::ReadPartitions()
{
    const unsigned int count = ReadLittle32(&m_logical_volume[VOLUME_MAP_COUNT]);
    const size_t maps_size = ReadLittle32(&m_logical_volume[VOLUME_MAPS_SIZE]);
    m_files.Partitions().clear();
    if (ReadLittle32(&m_logical_volume[VOLUME_BLOCK_SIZE]) != DISC_SECTOR_SIZE || maps_size > DISC_SECTOR_SIZE - VOLUME_MAPS)
    {
        return false;
    }
    size_t at = VOLUME_MAPS;
    for (unsigned int i = 0; i < count; i++)
    {
        const size_t left = VOLUME_MAPS + maps_size - at;
        const unsigned char *map = &m_logical_volume[0] + at;
        const size_t size = (left < 2) ? 0 : map[1];
        const size_t needed = (size == 0 || map[0] == MAP_PLAIN) ? MAP_PLAIN_SIZE : MAP_OTHER_SIZE;
        if (size < needed || size > left || !ReadPartitionMap(map))
        {
            return false;
        }
        at += size;
    }
    return true;
}

// The virtual and metadata partitions come after the one they are in
bool UdfVolume::ReadPartitionMap(const unsigned char *map)
{
    UdfPartition partition;
    const bool is_plain = map[0] == MAP_PLAIN;
    partition.number = ReadLittle16(map + (is_plain ? MAP_PLAIN_NUMBER : MAP_OTHER_NUMBER));
    partition.kind = UDF_PLAIN;
    partition.packet_blocks = 0;
    if (m_partitions.count(partition.number) == 0)
    {
        return false;
    }
    partition.first_sector = ReadLittle32(&m_partitions[partition.number][PARTITION_START]);
    bool ok = is_plain;
    if (!is_plain && has_name(map + MAP_OTHER_NAME, "*UDF Sparable Partition"))
    {
        ok = ReadSparingTable(map, partition);
    }
    else if (!is_plain && has_name(map + MAP_OTHER_NAME, "*UDF Virtual Partition"))
    {
        ok = ReadVirtualTable(partition);
    }
    else if (!is_plain && has_name(map + MAP_OTHER_NAME, "*UDF Metadata Partition"))
    {
        ok = ReadMetadata(map, partition);
    }
    m_files.Partitions().push_back(partition);
    return ok;
}

// There are copies of the table
bool UdfVolume::ReadSparingTable(const unsigned char *map, UdfPartition &partition)
{
    unsigned char data[DISC_SECTOR_SIZE];
    const size_t copies = (map[MAP_TABLE_COUNT] < MAP_TABLES_MAX) ? map[MAP_TABLE_COUNT] : MAP_TABLES_MAX;
    partition.kind = UDF_SPARABLE;
    partition.packet_blocks = ReadLittle16(map + MAP_PACKET_BLOCKS);
    unsigned int sector = 0;
    size_t copy = 0;
    bool found = false;
    while (copy < copies && !found)
    {
        sector = ReadLittle32(map + MAP_TABLES + 4 * copy);
        found = m_reader.ReadSector(sector, data) && has_name(data + SPARING_NAME, "*UDF Sparing Table");
        copy++;
    }
    if (!found || partition.packet_blocks == 0)
    {
        return false;
    }
    const unsigned int count = ReadLittle16(data + SPARING_COUNT);
    size_t at = SPARING_ENTRIES;
    for (unsigned int i = 0; i < count; i++)
    {
        if (at == DISC_SECTOR_SIZE)
        {
            at = 0;
            if (!m_reader.ReadSector(++sector, data))
            {
                return false;
            }
        }
        const unsigned int packet = ReadLittle32(data + at);
        if (packet < SPARING_UNUSED)
        {
            partition.replaced_packets[packet] = ReadLittle32(data + at + 4);
        }
        at += SPARING_ENTRY_SIZE;
    }
    return true;
}

// The plain or sparable one that a virtual or metadata partition is in
unsigned int UdfVolume::PartitionBelow(const UdfPartition &partition)
{
    const std::vector<UdfPartition> &partitions = m_files.Partitions();
    unsigned int i = 0;
    while (i < partitions.size() && partitions[i].number != partition.number)
    {
        i++;
    }
    return i;
}

// It's the last thing on the disc, but some drives count what they add after it
bool UdfVolume::ReadVirtualTable(UdfPartition &partition)
{
    static const unsigned int from_end[] = {1, 2, 3, 4, 151, 153};
    const unsigned int count = m_reader.SectorCount();
    partition.kind = UDF_VIRTUAL;
    for (size_t i = 0; i < sizeof(from_end) / sizeof(from_end[0]) && count > partition.first_sector + from_end[i]; i++)
    {
        const UdfAddress address = {PartitionBelow(partition), count - from_end[i] - partition.first_sector};
        UdfFile table;
        if (m_files.ReadFile(address, table) && ReadVirtualBlocks(table, partition.virtual_blocks))
        {
            return true;
        }
    }
    return false;
}

// Up to UDF 1.50 the table ends with its name, later ones start with their
// header's size
bool UdfVolume::ReadVirtualBlocks(const UdfFile &table, std::vector<unsigned int> &blocks)
{
    std::vector<unsigned char> contents;
    const bool is_new = table.type == UDF_TYPE_VIRTUAL_TABLE;
    if ((!is_new && table.type != UDF_TYPE_UNKNOWN) || !m_files.ReadContents(table, contents) || contents.size() < OLD_TABLE_END_SIZE)
    {
        return false;
    }
    const size_t old_end = contents.size() - OLD_TABLE_END_SIZE;
    if (!is_new && !has_name(&contents[old_end + 1], OLD_TABLE_NAME))
    {
        return false;
    }
    const size_t end = is_new ? contents.size() : old_end;
    blocks.clear();
    for (size_t at = is_new ? ReadLittle16(&contents[0]) : 0; at + 4 <= end; at += 4)
    {
        blocks.push_back(ReadLittle32(&contents[at]));
    }
    return true;
}

bool UdfVolume::ReadMetadata(const unsigned char *map, UdfPartition &partition)
{
    const unsigned int below = PartitionBelow(partition);
    const UdfAddress main = {below, ReadLittle32(map + MAP_METADATA)};
    const UdfAddress copy = {below, ReadLittle32(map + MAP_METADATA_COPY)};
    UdfFile file;
    partition.kind = UDF_METADATA;
    return (m_files.ReadFile(main, file) && m_files.FindRuns(file, partition.metadata)) ||
           (m_files.ReadFile(copy, file) && m_files.FindRuns(file, partition.metadata));
}

bool UdfVolume::ReadRoot()
{
    unsigned char data[DISC_SECTOR_SIZE];
    std::vector<DiscItem> items;
    if (!m_files.ReadBlock(ReadUdfAddress(&m_logical_volume[VOLUME_FILE_SET]), data) || ReadUdfTag(data) != UDF_TAG_FILE_SET)
    {
        return false;
    }
    const UdfAddress root = ReadUdfAddress(data + FILE_SET_ROOT);
    m_root.block = root.block;
    m_root.partition = root.partition;
    return ReadFolder(m_root, items);
}

static UdfAddress address_of(const DiscItem &item)
{
    const UdfAddress address = {item.partition, item.block};
    return address;
}

// What a path or the hard disk can't have becomes '_'
static std::string decode_name(const unsigned char *bytes, size_t size)
{
    if (size == 0)
    {
        return "";
    }
    return (bytes[0] == NAME_IN_WIDE_CHARACTERS) ? DecodeWideDiscName(bytes + 1, size - 1) : std::string((const char *)bytes + 1, size - 1);
}

bool UdfVolume::ReadFolder(const DiscItem &folder, std::vector<DiscItem> &items)
{
    UdfFile file;
    std::vector<unsigned char> names;
    items.clear();
    if (!m_files.ReadFile(address_of(folder), file) || file.type != UDF_TYPE_FOLDER || !m_files.ReadContents(file, names))
    {
        return false;
    }
    size_t at = 0;
    while (at + NAME_EXTRA < names.size() && ReadUdfTag(&names[at]) == UDF_TAG_NAME)
    {
        const unsigned char *entry = &names[at];
        const size_t name_at = NAME_EXTRA + ReadLittle16(entry + NAME_EXTRA_SIZE);
        const size_t size = name_at + entry[NAME_SIZE];
        if (at + size > names.size())
        {
            break;
        }
        const UdfAddress address = ReadUdfAddress(entry + NAME_FILE);
        DiscItem item = m_root;
        item.name = decode_name(entry + name_at, entry[NAME_SIZE]);
        item.is_folder = (entry[NAME_FLAGS] & NAME_IS_FOLDER) != 0;
        item.block = address.block;
        item.partition = address.partition;
        if ((entry[NAME_FLAGS] & (NAME_IS_DELETED | NAME_IS_PARENT)) == 0)
        {
            items.push_back(item);
        }
        at += (size + 3) & ~(size_t)3;
    }
    return true;
}

bool UdfVolume::ReadDetails(DiscItem &item)
{
    UdfFile file;
    if (!m_files.ReadFile(address_of(item), file))
    {
        return false;
    }
    item.size = item.is_folder ? 0 : file.size;
    item.modified = file.modified;
    return true;
}

bool UdfVolume::FindRuns(const DiscItem &item, std::vector<DiscRun> &runs)
{
    UdfFile file;
    return m_files.ReadFile(address_of(item), file) && m_files.FindRuns(file, runs);
}
