#ifndef CONSOLE_IDENTITY_H_
#define CONSOLE_IDENTITY_H_

// What is only this console's: its chips, and what its EEPROM has

#include "console_model.h"

// The three characters DescribeConsoleVersion() takes, empty if they can't be read
std::string ReadSmcVersion();
VideoChip ReadVideoChip();

// 12 digits
std::string ReadSerialNumber();
// The one hard disks are locked with, 32 hexadecimal digits
std::string ReadHardDiskKey();

#endif // CONSOLE_IDENTITY_H_
