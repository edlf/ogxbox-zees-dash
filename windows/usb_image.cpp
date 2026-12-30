#include "drive_folders.h"
#include "usb_stick.h"
#include <windows.h>

// Instead of usb_stick.cpp: the device is a file with a drive's sectors. An
// empty one of any size can be formatted by the dashboard.

static const unsigned int IMAGE_SECTOR_SIZE = 512;

static HANDLE g_Images[EXTERNAL_PLACES]; // NULL when closed

UsbStick::UsbStick() : m_unit(0), m_tag(0), m_sector_size(0), m_sector_count(0), m_write_protected(false), m_has_lost_medium(false)
{
}

void UsbStick::Attach(int port, int slot)
{
    m_unit = port * 2 + slot;
    m_sector_size = 0;
    m_sector_count = 0;
    m_write_protected = false;
}

UsbStick::State UsbStick::Start()
{
    if (g_Images[m_unit] != NULL)
    {
        CloseHandle(g_Images[m_unit]);
    }
    // Deleting the file is pulling the drive out
    const DWORD share = FILE_SHARE_READ | FILE_SHARE_DELETE;
    const HANDLE image = CreateFileA(UsbImageFile(m_unit).c_str(), GENERIC_READ | GENERIC_WRITE, share, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    g_Images[m_unit] = (image == INVALID_HANDLE_VALUE) ? NULL : image;
    LARGE_INTEGER size;
    if (g_Images[m_unit] == NULL || !GetFileSizeEx(image, &size) || size.QuadPart < IMAGE_SECTOR_SIZE)
    {
        return UNUSABLE;
    }
    m_sector_size = IMAGE_SECTOR_SIZE;
    m_sector_count = size.QuadPart / IMAGE_SECTOR_SIZE;
    return READY;
}

bool UsbStick::IsPresent() const
{
    return g_Images[m_unit] != NULL && IsPcFile(UsbImageFile(m_unit));
}

bool UsbStick::Read(unsigned long long sector, unsigned int count, void *data)
{
    return MoveSectors(true, sector, count, (unsigned char *)data);
}

bool UsbStick::Write(unsigned long long sector, unsigned int count, const void *data)
{
    return MoveSectors(false, sector, count, (unsigned char *)const_cast<void *>(data));
}

bool UsbStick::MoveSectors(bool in, unsigned long long sector, unsigned int count, unsigned char *data)
{
    LARGE_INTEGER offset;
    offset.QuadPart = sector * IMAGE_SECTOR_SIZE;
    const DWORD size = count * IMAGE_SECTOR_SIZE;
    DWORD moved = 0;
    if (!IsPresent() || sector + count > m_sector_count || !SetFilePointerEx(g_Images[m_unit], offset, NULL, FILE_BEGIN))
    {
        return false;
    }
    const BOOL is_done = in ? ReadFile(g_Images[m_unit], data, size, &moved, NULL) : WriteFile(g_Images[m_unit], data, size, &moved, NULL);
    return is_done && moved == size;
}

bool UsbStick::Flush()
{
    return IsPresent();
}
