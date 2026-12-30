#include "factory_video.h"
#include "eeprom_chip.h"
#include "factory_settings.h"
#include <string.h>

bool SetFactoryVideoForNow(unsigned int value)
{
    unsigned char section[FACTORY_SECTION_SIZE];
    unsigned char *kernel_copy = ReadEeprom(FACTORY_SECTION_START, section, sizeof(section)) ? FindKernelFactorySection(section) : NULL;
    if (kernel_copy != NULL)
    {
        SetFactoryVideo(kernel_copy, value);
    }
    return kernel_copy != NULL;
}

bool SaveFactoryVideo(unsigned int value)
{
    unsigned char old_section[FACTORY_SECTION_SIZE];
    unsigned char section[FACTORY_SECTION_SIZE];
    if (!ReadEeprom(FACTORY_SECTION_START, old_section, sizeof(old_section)) || !IsFactorySectionValid(old_section))
    {
        return false;
    }
    memcpy(section, old_section, sizeof(section));
    SetFactoryVideo(section, value);
    if (!WriteEeprom(FACTORY_SECTION_START, section, sizeof(section)) || !SetFactoryVideoForNow(value))
    {
        WriteEeprom(FACTORY_SECTION_START, old_section, sizeof(old_section));
        return false;
    }
    return true;
}
