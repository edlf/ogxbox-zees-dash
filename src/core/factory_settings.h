#ifndef FACTORY_SETTINGS_H_
#define FACTORY_SETTINGS_H_

// The part of the console's EEPROM the factory writes: the serial number, the MAC
// address and the TV standard, with a checksum. No XDK headers.

#include <stddef.h>

const size_t FACTORY_SECTION_START = 0x30; // In the EEPROM
const size_t FACTORY_SECTION_SIZE = 0x30;

// The console doesn't take a section whose checksum is wrong
bool IsFactorySectionValid(const unsigned char *section);
// Has the same serial number, MAC address and online key
bool IsSameConsole(const unsigned char *section, const unsigned char *other);
void UpdateFactoryChecksum(unsigned char *section);
// The value has the standard, the lines and the refresh rate. The checksum is
// made right too.
void SetFactoryVideo(unsigned char *section, unsigned int value);

#endif // FACTORY_SETTINGS_H_
