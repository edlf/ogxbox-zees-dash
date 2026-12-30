#include "factory_settings.h"
#include "little_endian.h"
#include <string.h>

// In the section
static const size_t CHECKSUM = 0;
static const size_t CHECKED_START = 4;
static const size_t VIDEO_STANDARD = 0x28;

// The sum with its carries added back, inverted
static unsigned int calculate_checksum(const unsigned char *section)
{
    unsigned long long sum = 0;
    for (size_t i = CHECKED_START; i < FACTORY_SECTION_SIZE; i += 4)
    {
        sum += ReadLittle32(section + i);
    }
    while ((sum >> 32) != 0)
    {
        sum = (sum & 0xFFFFFFFF) + (sum >> 32);
    }
    return ~(unsigned int)sum;
}

bool IsFactorySectionValid(const unsigned char *section)
{
    return ReadLittle32(section + CHECKSUM) == calculate_checksum(section);
}

bool IsSameConsole(const unsigned char *section, const unsigned char *other)
{
    return memcmp(section + CHECKED_START, other + CHECKED_START, VIDEO_STANDARD - CHECKED_START) == 0;
}

void UpdateFactoryChecksum(unsigned char *section)
{
    WriteLittle32(section + CHECKSUM, calculate_checksum(section));
}

void SetFactoryVideo(unsigned char *section, unsigned int value)
{
    WriteLittle32(section + VIDEO_STANDARD, value);
    UpdateFactoryChecksum(section);
}
