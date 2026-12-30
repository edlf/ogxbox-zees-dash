#include "ata_data.h"
#include "text_utils.h"

static const unsigned int SECTOR_SIZE = 512;

// In words
enum IdentityField
{
    IDENTITY_SERIAL = 10,
    IDENTITY_FIRMWARE = 23,
    IDENTITY_MODEL = 27,
    IDENTITY_VALID_FIELDS = 53,
    IDENTITY_SECTORS_28 = 60,
    IDENTITY_COMMANDS = 82,
    IDENTITY_MORE_COMMANDS = 83,
    IDENTITY_COMMANDS_ON = 85,
    IDENTITY_ULTRA_DMA = 88,
    IDENTITY_RESET_RESULT = 93,
    IDENTITY_SECTORS_48 = 100,
    IDENTITY_SECTOR_SIZE = 106,
    IDENTITY_SECURITY = 128,
    IDENTITY_ROTATION = 217
};

static unsigned int read_word(const unsigned char *data, int word)
{
    return data[2 * word] | (data[2 * word + 1] << 8);
}

static uint64_t read_number(const unsigned char *data, int bytes)
{
    uint64_t number = 0;
    for (int i = bytes - 1; i >= 0; i--)
    {
        number = (number << 8) | data[i];
    }
    return number;
}

// Each word has its first character in the high byte
static std::string read_text(const unsigned char *data, int word, int words)
{
    std::string text;
    for (int i = 0; i < 2 * words; i++)
    {
        const char character = (char)data[2 * word + (i ^ 1)];
        text += (character < ' ' || character > '~') ? ' ' : character;
    }
    return Trim(text);
}

// Bits 15 and 14 say if a word like this was filled in
static bool is_filled_in(unsigned int word)
{
    return (word & 0xC000) == 0x4000;
}

static int highest_bit(unsigned int bits)
{
    int highest = -1;
    for (int i = 0; i < 8; i++)
    {
        highest = (bits & (1 << i)) ? i : highest;
    }
    return highest;
}

static uint64_t read_sectors(const unsigned char *data)
{
    const unsigned int commands = read_word(data, IDENTITY_MORE_COMMANDS);
    const bool has_48_bits = is_filled_in(commands) && (commands & 0x0400) != 0;
    return has_48_bits ? read_number(data + 2 * IDENTITY_SECTORS_48, 8) : read_number(data + 2 * IDENTITY_SECTORS_28, 4);
}

static unsigned int read_physical_sector(unsigned int sizes)
{
    const bool has_several = is_filled_in(sizes) && (sizes & 0x2000) != 0;
    return has_several ? SECTOR_SIZE << (sizes & 0x000F) : SECTOR_SIZE;
}

static DiskLock read_lock(unsigned int security)
{
    if ((security & 0x0001) == 0)
    {
        return LOCK_IMPOSSIBLE;
    }
    return (security & 0x0002) != 0 ? LOCK_ON : LOCK_OFF;
}

static IdeCable read_cable(unsigned int reset_result)
{
    if (!is_filled_in(reset_result))
    {
        return CABLE_NOT_REPORTED;
    }
    return (reset_result & 0x2000) != 0 ? CABLE_80_WIRES : CABLE_40_WIRES;
}

DriveIdentity ReadDriveIdentity(const unsigned char *data)
{
    const bool has_ultra_dma = (read_word(data, IDENTITY_VALID_FIELDS) & 0x0004) != 0;
    const unsigned int ultra_dma = has_ultra_dma ? read_word(data, IDENTITY_ULTRA_DMA) : 0;
    DriveIdentity identity;
    identity.model = read_text(data, IDENTITY_MODEL, 20);
    identity.serial = read_text(data, IDENTITY_SERIAL, 10);
    identity.firmware = read_text(data, IDENTITY_FIRMWARE, 4);
    identity.sectors = read_sectors(data);
    identity.physical_sector_bytes = read_physical_sector(read_word(data, IDENTITY_SECTOR_SIZE));
    identity.rotation_rate = read_word(data, IDENTITY_ROTATION);
    identity.has_smart = (read_word(data, IDENTITY_COMMANDS) & read_word(data, IDENTITY_COMMANDS_ON) & 0x0001) != 0;
    identity.lock = read_lock(read_word(data, IDENTITY_SECURITY));
    identity.ultra_dma = highest_bit(ultra_dma >> 8);
    identity.fastest_ultra_dma = highest_bit(ultra_dma & 0xFF);
    identity.cable = read_cable(read_word(data, IDENTITY_RESET_RESULT));
    return identity;
}

static const int ATTRIBUTES_START = 2;
static const int ATTRIBUTE_COUNT = 30;
static const int ATTRIBUTE_BYTES = 12;
static const int ATTRIBUTE_VALUE = 5; // The maker's own count, after the scaled ones
// Some disks have other things in the upper bytes
static const int COUNT_BYTES = 4;

// The table's numbers for them
enum SmartAttribute
{
    SMART_REPLACED_SECTORS = 5,
    SMART_HOURS_ON = 9,
    SMART_TIMES_STARTED = 12,
    SMART_AIRFLOW_TEMPERATURE = 190,
    SMART_TEMPERATURE = 194,
    SMART_UNREADABLE_SECTORS = 197
};

static int64_t read_attribute(const unsigned char *data, SmartAttribute attribute, int bytes)
{
    for (int i = 0; i < ATTRIBUTE_COUNT; i++)
    {
        const unsigned char *entry = data + ATTRIBUTES_START + i * ATTRIBUTE_BYTES;
        if (entry[0] == attribute)
        {
            return (int64_t)read_number(entry + ATTRIBUTE_VALUE, bytes);
        }
    }
    return -1;
}

SmartValues ReadSmartValues(const unsigned char *data)
{
    // The upper bytes have the lowest and highest so far
    const int temperature = (int)read_attribute(data, SMART_TEMPERATURE, 1);
    SmartValues values;
    values.temperature = (temperature > 0) ? temperature : (int)read_attribute(data, SMART_AIRFLOW_TEMPERATURE, 1);
    values.hours_on = read_attribute(data, SMART_HOURS_ON, COUNT_BYTES);
    values.times_started = read_attribute(data, SMART_TIMES_STARTED, COUNT_BYTES);
    values.replaced_sectors = read_attribute(data, SMART_REPLACED_SECTORS, COUNT_BYTES);
    values.unreadable_sectors = read_attribute(data, SMART_UNREADABLE_SECTORS, COUNT_BYTES);
    return values;
}
