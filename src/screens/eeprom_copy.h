#ifndef EEPROM_COPY_H_
#define EEPROM_COPY_H_

#include "console_video.h"
#include "eeprom_image.h"
#include <string>

// What the EEPROM's menus change only once the settings close
struct EepromCopy
{
    ConsoleIdentity identity;
    ConsoleVideo video;
    unsigned long audio_flags;
    std::string backup; // The file to restore instead, or empty
    bool wants_reset;   // Of the owner's settings, instead
};

#endif // EEPROM_COPY_H_
