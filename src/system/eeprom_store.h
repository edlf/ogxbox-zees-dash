#ifndef EEPROM_STORE_H_
#define EEPROM_STORE_H_

// What is only this console's in its EEPROM, and backups of all of it. Those
// that return a text say what went wrong, nothing if all is well.

#include "eeprom_image.h"

// Empty texts if the chip doesn't answer
ConsoleIdentity ReadConsoleIdentity();
// After a backup. The console uses it from its next start.
std::string SaveConsoleIdentity(const ConsoleIdentity &identity);

// Beside the dashboard
std::string EepromBackupFolder();
// path is the file it made
std::string BackUpEeprom(std::string &path);
// Whether this console would start with it
std::string CheckEepromBackup(const std::string &path);
bool HasOtherHardDiskKey(const std::string &path);

// Both after a backup of what is there now. The kernel doesn't know of them:
// restart the console.
std::string RestoreEeprom(const std::string &path);
// The language, the time zone, the TV's modes and all else but the identity
std::string ResetOwnerSettings();

#endif // EEPROM_STORE_H_
