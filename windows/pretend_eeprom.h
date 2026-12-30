#ifndef PRETEND_EEPROM_H_
#define PRETEND_EEPROM_H_

// The console's EEPROM, in Drives\EEPROM.bin. It's made with the settings of an
// American console the first time.

#include <windows.h>

const UCHAR EEPROM_ADDRESS = 0xA8; // On the system management bus

USHORT ReadEepromWord(UCHAR at);
void WriteEepromWord(UCHAR at, USHORT word);

// The kernel's numbered settings. Every one that is saved is a number of 4 bytes.
bool ReadEepromSetting(ULONG setting, void *value, ULONG size);
bool WriteEepromSetting(ULONG setting, const void *value, ULONG size);

#endif // PRETEND_EEPROM_H_
