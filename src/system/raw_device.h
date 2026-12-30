#ifndef RAW_DEVICE_H_
#define RAW_DEVICE_H_

#include <xtl.h>
#include <string>

// In bytes, both 0 if they aren't known
struct DiskRange
{
    unsigned long long start;
    unsigned long long length;
};

// A disk's or memory unit's bytes, whatever file system it has. Offsets and
// sizes are whole sectors.
class RawDevice
{
  public:
    RawDevice();
    ~RawDevice();

    bool Open(const std::string &device);
    // For the DVD drive
    bool OpenReadOnly(const std::string &device);
    bool Read(unsigned long long offset, void *data, DWORD size);
    // And reads it back to compare
    bool Write(unsigned long long offset, const void *data, DWORD size);
    // Where the partition or memory unit is on its disk
    DiskRange Range();
    unsigned long long Size()
    {
        return Range().length;
    }
    // Of the whole disk one of its partitions is on, 0 if it isn't known
    unsigned long long DiskSectors();
    // Of the disc in the DVD drive, 0 if it isn't known
    unsigned long long DiscSectors();
    // Like DeviceIoControl()
    bool Control(DWORD code, void *input, DWORD input_size, void *output, DWORD output_size);

  private:
    RawDevice(const RawDevice &);
    RawDevice &operator=(const RawDevice &);

    unsigned long long SectorsFrom(DWORD geometry_code);
    bool OpenFor(const std::string &device, ACCESS_MASK access);

    HANDLE m_file; // NULL when closed
};

#endif // RAW_DEVICE_H_
