#ifndef CONSOLE_SETTINGS_H_
#define CONSOLE_SETTINGS_H_

#include <windows.h>

// What an Xbox keeps on the hard disk outside the drives, in
// Drives\Console.ini. False if it isn't there, or has another size.
bool LoadConsoleSetting(const char *name, void *value, DWORD size);
bool SaveConsoleSetting(const char *name, const void *value, DWORD size);

// In the EEPROM (pretend_eeprom.h). 0 for numbers that were never saved.
DWORD ReadConsoleNumber(ULONG setting);

#endif // CONSOLE_SETTINGS_H_
