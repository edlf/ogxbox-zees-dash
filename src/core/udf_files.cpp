#include "udf_files.h"
#include "little_endian.h"

static const size_t TAG_SIZE = 16;
static const size_t TAG_CHECKSUM = 4;

// A file's description
static const size_t FILE_TYPE = 27;
static const size_t FILE_FLAGS = 34;
static const size_t FILE_SIZE = 56;
static const unsigned int ALLOCATION_MASK = 7;

// A list of extents that goes on in another block
static const size_t MORE_EXTENTS_SIZE = 20;
static const size_t MORE_EXTENTS = 24;
static const int MORE_EXTENTS_MAX = 4096; // More are a circle

// An extent: its size and kind, and where it is
static const size_t SHORT_ADDRESS_SIZE = 8;
static const size_t LONG_ADDRESS_SIZE = 16;
static const unsigned int EXTENT_SIZE_MASK = 0x3FFFFFFF;
static const unsigned int EXTENT_RECORDED = 0;
static const unsigned int EXTENT_CONTINUES = 3;

static const unsigned int NO_BLOCK = 0xFFFFFFFF;
static const unsigned int ALL_THE_REST = 0xFFFFFFFF;
static const unsigned long long CONTENTS_MAX = 8 * 1024 * 1024; // Longer ones are damaged

// Both kinds of description have the same fields in other places
struct FileLayout
{
    size_t modified;
    size_t attributes_size;
    size_t extents_size;
    size_t attributes;
};

static const FileLayout FILE_LAYOUT = {84, 168, 172, 176};
static const FileLayout EXTENDED_FILE_LAYOUT = {92, 208, 212, 216};

unsigned int ReadUdfTag(const unsigned char *descriptor)
{
    unsigned char sum = 0;
    for (size_t i = 0; i < TAG_SIZE; i++)
    {
        sum = (unsigned char)(sum + (i == TAG_CHECKSUM ? 0 : descriptor[i]));
    }
    return (sum == descriptor[TAG_CHECKSUM]) ? ReadLittle16(descriptor) : 0;
}

UdfAddress ReadUdfAddress(const unsigned char *bytes)
{
    const UdfAddress address = {ReadLittle16(bytes + 8), ReadLittle32(bytes + 4)};
    return address;
}

static DiscTime read_time(const unsigned char *bytes)
{
    static const int NO_ZONE = -2047;
    const int zone = ReadLittle16(bytes) & 0xFFF; // 12 bits with a sign
    const int minutes_east = (zone < 2048) ? zone : zone - 4096;
    const DiscTime time = {(int)ReadLittle16(bytes + 2), bytes[4], bytes[5], bytes[6], bytes[7], bytes[8], (minutes_east == NO_ZONE) ? 0 : minutes_east};
    return time;
}

// How many blocks from there on follow each other on the disc
bool UdfFiles::FindSectors(const UdfAddress &address, unsigned int &sector, unsigned int &count) const
{
    if (address.partition >= m_partitions.size())
    {
        return false;
    }
    const UdfPartition &partition = m_partitions[address.partition];
    const unsigned int block = address.block;
    sector = partition.first_sector + block;
    count = ALL_THE_REST;
    if (partition.kind == UDF_SPARABLE)
    {
        const unsigned int in_packet = block % partition.packet_blocks;
        const std::map<unsigned int, unsigned int>::const_iterator replaced = partition.replaced_packets.find(block - in_packet);
        sector = (replaced == partition.replaced_packets.end()) ? sector : replaced->second + in_packet;
        count = partition.packet_blocks - in_packet;
    }
    else if (partition.kind == UDF_VIRTUAL)
    {
        const bool is_known = block < partition.virtual_blocks.size() && partition.virtual_blocks[block] != NO_BLOCK;
        sector = is_known ? partition.first_sector + partition.virtual_blocks[block] : 0;
        count = 1;
        return is_known;
    }
    else if (partition.kind == UDF_METADATA)
    {
        unsigned long long skipped = (unsigned long long)block * DISC_SECTOR_SIZE;
        size_t i = 0;
        while (i < partition.metadata.size() && skipped >= partition.metadata[i].size)
        {
            skipped -= partition.metadata[i].size;
            i++;
        }
        if (i == partition.metadata.size() || partition.metadata[i].is_empty)
        {
            return false;
        }
        sector = partition.metadata[i].first_sector + (unsigned int)(skipped / DISC_SECTOR_SIZE);
        count = (unsigned int)((partition.metadata[i].size - skipped + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE);
    }
    return true;
}

bool UdfFiles::ReadBlock(const UdfAddress &address, unsigned char *data)
{
    unsigned int sector;
    unsigned int count;
    return FindSectors(address, sector, count) && m_reader.ReadSector(sector, data);
}

bool UdfFiles::ReadFile(const UdfAddress &address, UdfFile &file)
{
    unsigned char data[DISC_SECTOR_SIZE];
    unsigned int count;
    if (!FindSectors(address, file.sector, count) || !m_reader.ReadSector(file.sector, data))
    {
        return false;
    }
    const unsigned int tag = ReadUdfTag(data);
    if (tag != UDF_TAG_FILE && tag != UDF_TAG_EXTENDED_FILE)
    {
        return false;
    }
    const FileLayout &layout = (tag == UDF_TAG_FILE) ? FILE_LAYOUT : EXTENDED_FILE_LAYOUT;
    const unsigned int room = DISC_SECTOR_SIZE - (unsigned int)layout.attributes;
    const unsigned int attributes_size = ReadLittle32(data + layout.attributes_size);
    const unsigned int extents_size = ReadLittle32(data + layout.extents_size);
    if (attributes_size > room || extents_size > room - attributes_size)
    {
        return false;
    }
    file.type = data[FILE_TYPE];
    file.size = ReadLittle64(data + FILE_SIZE);
    file.modified = read_time(data + layout.modified);
    file.allocation = ReadLittle16(data + FILE_FLAGS) & ALLOCATION_MASK;
    file.partition = address.partition;
    file.extents_at = (unsigned int)layout.attributes + attributes_size;
    file.extents.assign(data + file.extents_at, data + file.extents_at + extents_size);
    return true;
}

static bool does_follow(const DiscRun &run, const DiscRun &next)
{
    if (run.is_empty || next.is_empty)
    {
        return run.is_empty && next.is_empty;
    }
    const unsigned long long end = run.first_byte + run.size;
    return next.first_byte == 0 && end % DISC_SECTOR_SIZE == 0 && run.first_sector + end / DISC_SECTOR_SIZE == next.first_sector;
}

static void add_run(const DiscRun &run, std::vector<DiscRun> &runs)
{
    if (!runs.empty() && does_follow(runs.back(), run))
    {
        runs.back().size += run.size;
    }
    else
    {
        runs.push_back(run);
    }
}

static void add_zeros(unsigned long long size, std::vector<DiscRun> &runs)
{
    const DiscRun run = {0, 0, size, true};
    add_run(run, runs);
}

bool UdfFiles::AddExtent(UdfAddress address, unsigned int size, std::vector<DiscRun> &runs) const
{
    while (size > 0)
    {
        unsigned int sector;
        unsigned int count;
        if (!FindSectors(address, sector, count))
        {
            return false;
        }
        const unsigned long long room = (unsigned long long)count * DISC_SECTOR_SIZE;
        const unsigned int part = (size < room) ? size : (unsigned int)room;
        const DiscRun run = {sector, 0, part, false};
        add_run(run, runs);
        address.block += count;
        size -= part;
    }
    return true;
}

bool UdfFiles::ReadMoreExtents(const UdfAddress &address, std::vector<unsigned char> &extents)
{
    unsigned char data[DISC_SECTOR_SIZE];
    if (!ReadBlock(address, data) || ReadUdfTag(data) != UDF_TAG_EXTENTS)
    {
        return false;
    }
    const unsigned int size = ReadLittle32(data + MORE_EXTENTS_SIZE);
    if (size > DISC_SECTOR_SIZE - MORE_EXTENTS)
    {
        return false;
    }
    extents.assign(data + MORE_EXTENTS, data + MORE_EXTENTS + size);
    return true;
}

bool UdfFiles::AddExtents(const UdfFile &file, std::vector<DiscRun> &runs)
{
    const bool is_short = file.allocation == UDF_SHORT_ADDRESSES;
    const size_t step = is_short ? SHORT_ADDRESS_SIZE : LONG_ADDRESS_SIZE;
    std::vector<unsigned char> extents = file.extents;
    unsigned long long covered = 0;
    int lists = 1;
    size_t at = 0;
    while (at + step <= extents.size() && covered < file.size)
    {
        const unsigned char *extent = &extents[at];
        const unsigned int size = ReadLittle32(extent) & EXTENT_SIZE_MASK;
        const unsigned int kind = ReadLittle32(extent) >> 30;
        const UdfAddress address = {is_short ? file.partition : ReadLittle16(extent + 8), ReadLittle32(extent + 4)};
        at += step;
        if (size == 0)
        {
            return true;
        }
        if (kind == EXTENT_CONTINUES)
        {
            if (++lists > MORE_EXTENTS_MAX || !ReadMoreExtents(address, extents))
            {
                return false;
            }
            at = 0;
            continue;
        }
        covered += size;
        if (kind != EXTENT_RECORDED)
        {
            add_zeros(size, runs);
        }
        else if (!AddExtent(address, size, runs))
        {
            return false;
        }
    }
    return true;
}

// The last extent can be longer than the file, and what is missing is zeros
static void fit_runs(unsigned long long size, std::vector<DiscRun> &runs)
{
    unsigned long long left = size;
    size_t count = 0;
    while (count < runs.size() && left > 0)
    {
        runs[count].size = (runs[count].size < left) ? runs[count].size : left;
        left -= runs[count].size;
        count++;
    }
    runs.resize(count);
    if (left > 0)
    {
        add_zeros(left, runs);
    }
}

bool UdfFiles::FindRuns(const UdfFile &file, std::vector<DiscRun> &runs)
{
    runs.clear();
    if (file.allocation == UDF_EMBEDDED)
    {
        const DiscRun run = {file.sector, file.extents_at, file.size, false};
        runs.push_back(run);
        return file.size <= file.extents.size();
    }
    const bool is_known = file.allocation == UDF_SHORT_ADDRESSES || file.allocation == UDF_LONG_ADDRESSES;
    if (!is_known || !AddExtents(file, runs))
    {
        return false;
    }
    fit_runs(file.size, runs);
    return true;
}

bool UdfFiles::ReadContents(const UdfFile &file, std::vector<unsigned char> &contents)
{
    std::vector<DiscRun> runs;
    contents.clear();
    if (file.size > CONTENTS_MAX || !FindRuns(file, runs))
    {
        return false;
    }
    for (size_t i = 0; i < runs.size(); i++)
    {
        unsigned int skipped = runs[i].first_byte;
        unsigned int sector = runs[i].first_sector;
        unsigned int left = (unsigned int)runs[i].size;
        while (left > 0)
        {
            unsigned char data[DISC_SECTOR_SIZE] = {0};
            if (!runs[i].is_empty && !m_reader.ReadSector(sector, data))
            {
                return false;
            }
            const unsigned int part = (left < DISC_SECTOR_SIZE - skipped) ? left : DISC_SECTOR_SIZE - skipped;
            contents.insert(contents.end(), data + skipped, data + skipped + part);
            left -= part;
            skipped = 0;
            sector++;
        }
    }
    return true;
}
