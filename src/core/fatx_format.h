#ifndef FATX_FORMAT_H_
#define FATX_FORMAT_H_

// Makes an empty FATX file system the way the Xbox kernel lays it out: a 4 KB
// header, an empty FAT and an empty root folder. The same as XBpartitioner's. No
// XDK headers.

#include <stdint.h>
#include <string>

// The volume, which nothing may have mounted
class FatxTarget
{
  public:
    virtual ~FatxTarget()
    {
    }
    virtual bool Write(uint64_t offset, const void *data, size_t size) = 0;
    virtual void SetPercent(int percent) = 0;
};

struct FatxVolume
{
    uint64_t bytes;
    bool is_memory_unit;
};

// For the volume's size: a hard disk's grow past 256 GB, like XBpartitioner's
uint32_t FatxClusterBytes(const FatxVolume &volume);

// The old header goes first and the new one comes last: one that is interrupted
// reads as not formatted, never as a mix of both.
bool FormatFatx(FatxTarget &target, const FatxVolume &volume, uint32_t serial);

#endif // FATX_FORMAT_H_
