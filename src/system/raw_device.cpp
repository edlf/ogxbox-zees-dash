#include "raw_device.h"
#include "kernel.h"
#include <vector>

static const ULONG OBJECT_IGNORE_CASE = 0x40;
static const ULONG OPEN_SYNCHRONOUSLY = 0x20;

static const DWORD GET_PARTITION_INFO = 0x74004; // IOCTL_DISK_GET_PARTITION_INFO

static const DWORD GET_DISK_GEOMETRY = 0x70000; // IOCTL_DISK_GET_DRIVE_GEOMETRY
static const DWORD GET_DISC_GEOMETRY = 0x2404C; // IOCTL_CDROM_GET_DRIVE_GEOMETRY

struct PartitionInfo
{
    LARGE_INTEGER start;
    LARGE_INTEGER length;
    DWORD hidden_sectors;
    DWORD number;
    BYTE kind[4];
};

// The Xbox's kernel has all sectors where others have the cylinders
struct DiskGeometry
{
    LARGE_INTEGER sectors;
    DWORD media;
    DWORD tracks;
    DWORD track_sectors;
    DWORD sector_bytes;
};

RawDevice::RawDevice() : m_file(NULL)
{
}

RawDevice::~RawDevice()
{
    if (m_file != NULL)
    {
        NtClose(m_file);
    }
}

bool RawDevice::Open(const std::string &device)
{
    return OpenFor(device, GENERIC_READ | GENERIC_WRITE);
}

bool RawDevice::OpenReadOnly(const std::string &device)
{
    return OpenFor(device, GENERIC_READ);
}

bool RawDevice::OpenFor(const std::string &device, ACCESS_MASK access)
{
    if (m_file != NULL)
    {
        NtClose(m_file);
    }
    KernelString name = MakeKernelString(device);
    KernelObject object = {NULL, &name, OBJECT_IGNORE_CASE};
    KernelStatus status;
    const NTSTATUS result = NtOpenFile(&m_file, access | SYNCHRONIZE, &object, &status, FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_SYNCHRONOUSLY);
    if (result < 0)
    {
        m_file = NULL;
    }
    return m_file != NULL;
}

bool RawDevice::Read(unsigned long long offset, void *data, DWORD size)
{
    KernelStatus status = {0, 0};
    LARGE_INTEGER start;
    start.QuadPart = offset;
    return NtReadFile(m_file, NULL, NULL, NULL, &status, data, size, &start) >= 0 && status.Information == size;
}

bool RawDevice::Write(unsigned long long offset, const void *data, DWORD size)
{
    KernelStatus status = {0, 0};
    LARGE_INTEGER start;
    std::vector<unsigned char> written(size);
    start.QuadPart = offset;
    return NtWriteFile(m_file, NULL, NULL, NULL, &status, const_cast<void *>(data), size, &start) >= 0 && status.Information == size &&
           Read(offset, &written[0], size) && memcmp(&written[0], data, size) == 0;
}

DiskRange RawDevice::Range()
{
    PartitionInfo info;
    DiskRange range = {0, 0};
    memset(&info, 0, sizeof(info));
    if (Control(GET_PARTITION_INFO, NULL, 0, &info, sizeof(info)))
    {
        range.start = info.start.QuadPart;
        range.length = info.length.QuadPart;
    }
    return range;
}

unsigned long long RawDevice::DiskSectors()
{
    return SectorsFrom(GET_DISK_GEOMETRY);
}

unsigned long long RawDevice::DiscSectors()
{
    return SectorsFrom(GET_DISC_GEOMETRY);
}

unsigned long long RawDevice::SectorsFrom(DWORD geometry_code)
{
    DiskGeometry geometry;
    memset(&geometry, 0, sizeof(geometry));
    return Control(geometry_code, NULL, 0, &geometry, sizeof(geometry)) ? geometry.sectors.QuadPart : 0;
}

bool RawDevice::Control(DWORD code, void *input, DWORD input_size, void *output, DWORD output_size)
{
    DWORD returned = 0;
    return DeviceIoControl(m_file, code, input, input_size, output, output_size, &returned, NULL) != FALSE;
}
