#ifndef FACTORY_VIDEO_H_
#define FACTORY_VIDEO_H_

// Changes the console's TV standard, which most kernels refuse to do. They keep
// a copy of the EEPROM in memory, for all programs until the console is turned
// off. The values are SetFactoryVideo()'s.

// Only in the kernel's copy
bool SetFactoryVideoForNow(unsigned int value);
// In the EEPROM too. False if it couldn't be written; what was there is put back
// then.
bool SaveFactoryVideo(unsigned int value);

#endif // FACTORY_VIDEO_H_
