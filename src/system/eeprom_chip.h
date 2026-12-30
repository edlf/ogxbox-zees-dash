#ifndef EEPROM_CHIP_H_
#define EEPROM_CHIP_H_

// The console's EEPROM itself, and the copy of it the kernel keeps in memory for
// all programs until the console is turned off

#include <stddef.h>

// start and size are even. False if the chip doesn't answer.
bool ReadEeprom(size_t start, unsigned char *bytes, size_t size);
// Only what is different, and reads it back. False if it isn't all there: part
// of it can be.
bool WriteEeprom(size_t start, const unsigned char *bytes, size_t size);

// The kernel's copy of the section the factory writes (factory_settings.h), which
// is like the one given but for its TV standard. NULL if it isn't found.
unsigned char *FindKernelFactorySection(const unsigned char *section);

#endif // EEPROM_CHIP_H_
