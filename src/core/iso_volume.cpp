#include "iso_volume.h"
#include "little_endian.h"
#include <string.h>

static const unsigned int FIRST_DESCRIPTOR = 16;
static const unsigned int DESCRIPTORS_MAX = 32;
static const char DESCRIPTOR_MARK[] = "CD001";
static const unsigned char DESCRIPTOR_PRIMARY = 1;
static const unsigned char DESCRIPTOR_JOLIET = 2;
static const unsigned char DESCRIPTOR_END = 255;
static const size_t DESCRIPTOR_ESCAPES = 88;
static const size_t DESCRIPTOR_ROOT = 156;

// A folder's records
static const size_t RECORD_SECTOR = 2;
static const size_t RECORD_SIZE = 10;
static const size_t RECORD_TIME = 18;
static const size_t RECORD_FLAGS = 25;
static const size_t RECORD_NAME_SIZE = 32;
static const size_t RECORD_NAME = 33;
static const unsigned char FLAG_FOLDER = 2;
static const unsigned char FLAG_CONTINUES = 128; // In the next record

static const unsigned long long FOLDER_MAX = 16 * 1024 * 1024; // Longer ones are damaged

static bool is_joliet(const unsigned char *descriptor)
{
    const unsigned char *escapes = descriptor + DESCRIPTOR_ESCAPES;
    return descriptor[0] == DESCRIPTOR_JOLIET && escapes[0] == '%' && escapes[1] == '/' && (escapes[2] == '@' || escapes[2] == 'C' || escapes[2] == 'E');
}

// Without the version, "README.TXT;1", and the dot of a name that has no type
static std::string without_version(const std::string &name)
{
    const std::string plain = name.substr(0, name.find(';'));
    return (plain.size() > 1 && plain[plain.size() - 1] == '.') ? plain.substr(0, plain.size() - 1) : plain;
}

static DiscTime read_time(const unsigned char *bytes)
{
    const int quarters_east = (bytes[6] < 128) ? bytes[6] : bytes[6] - 256;
    const DiscTime time = {1900 + bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], quarters_east * 15};
    return time;
}

IsoVolume::IsoVolume(SectorReader &reader) : m_reader(reader), m_long_names(false)
{
    m_root.is_folder = true;
    m_root.block = 0;
    m_root.partition = 0;
    m_root.size = 0;
    memset(&m_root.modified, 0, sizeof(m_root.modified));
}

DiscItem IsoVolume::ParseItem(const unsigned char *record) const
{
    DiscItem item;
    const size_t name_size = record[RECORD_NAME_SIZE];
    const unsigned char *name = record + RECORD_NAME;
    item.is_folder = (record[RECORD_FLAGS] & FLAG_FOLDER) != 0;
    item.block = ReadLittle32(record + RECORD_SECTOR) + record[1]; // After its extended attributes
    item.partition = 0;
    item.size = ReadLittle32(record + RECORD_SIZE);
    item.modified = read_time(record + RECORD_TIME);
    item.name = without_version(m_long_names ? DecodeWideDiscName(name, name_size) : std::string((const char *)name, name_size));
    return item;
}

bool IsoVolume::OpenFormat()
{
    unsigned char sector[DISC_SECTOR_SIZE];
    bool found = false;
    m_long_names = false;
    for (unsigned int i = 0; i < DESCRIPTORS_MAX && !m_long_names; i++)
    {
        if (!m_reader.ReadSector(FIRST_DESCRIPTOR + i, sector) || memcmp(sector + 1, DESCRIPTOR_MARK, sizeof(DESCRIPTOR_MARK) - 1) != 0 ||
            sector[0] == DESCRIPTOR_END)
        {
            break;
        }
        const bool joliet = is_joliet(sector);
        if (sector[0] == DESCRIPTOR_PRIMARY || joliet)
        {
            m_root = ParseItem(sector + DESCRIPTOR_ROOT);
            m_long_names = joliet;
            found = true;
        }
    }
    return found;
}

// A record never crosses a sector's end; the rest of the sector is empty
bool IsoVolume::ReadFolder(const DiscItem &folder, std::vector<DiscItem> &items)
{
    unsigned char sector[DISC_SECTOR_SIZE];
    bool continues = false;
    if (folder.size > FOLDER_MAX)
    {
        return false;
    }
    const unsigned int sectors = (unsigned int)((folder.size + DISC_SECTOR_SIZE - 1) / DISC_SECTOR_SIZE);
    for (unsigned int i = 0; i < sectors; i++)
    {
        if (!m_reader.ReadSector(folder.block + i, sector))
        {
            return false;
        }
        size_t at = 0;
        while (at + RECORD_NAME < DISC_SECTOR_SIZE && sector[at] > RECORD_NAME && at + sector[at] <= DISC_SECTOR_SIZE)
        {
            const unsigned char *record = sector + at;
            const bool is_dots = record[RECORD_NAME_SIZE] == 1 && record[RECORD_NAME] <= 1; // The folder itself, and the one it's in
            const bool name_fits = RECORD_NAME + record[RECORD_NAME_SIZE] <= record[0];
            if (!is_dots && name_fits)
            {
                const DiscItem item = ParseItem(record);
                if (continues && !items.empty())
                {
                    items.back().size += item.size;
                }
                else
                {
                    items.push_back(item);
                }
                continues = (record[RECORD_FLAGS] & FLAG_CONTINUES) != 0;
            }
            at += record[0];
        }
    }
    return true;
}

bool IsoVolume::ReadDetails(DiscItem &)
{
    return true;
}

bool IsoVolume::FindRuns(const DiscItem &file, std::vector<DiscRun> &runs)
{
    const DiscRun run = {file.block, 0, file.size, false};
    runs.assign(1, run);
    return true;
}
