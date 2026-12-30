#include "drive_starter.h"
#include "drives.h"
#include "usb_drives.h"

DriveStarter::DriveStarter() : m_thread(NULL)
{
}

DriveStarter::~DriveStarter()
{
    if (IsRunning())
    {
        Finish();
    }
}

void DriveStarter::Begin(const PluggedDevice &device)
{
    const StartedDrive none = {0, false, false, ""};
    m_device = device;
    m_result = none;
    m_thread = CreateThread(NULL, 0, StartThread, this, 0, NULL);
}

bool DriveStarter::IsDone() const
{
    return WaitForSingleObject(m_thread, 0) == WAIT_OBJECT_0;
}

const StartedDrive &DriveStarter::Finish()
{
    WaitForSingleObject(m_thread, INFINITE);
    CloseHandle(m_thread);
    m_thread = NULL;
    return m_result;
}

DWORD WINAPI DriveStarter::StartThread(LPVOID starter)
{
    static_cast<DriveStarter *>(starter)->Start();
    return 0;
}

void DriveStarter::Start()
{
    if (!MountMemoryUnit())
    {
        MountUsb();
    }
}

bool DriveStarter::MountMemoryUnit()
{
    const std::string root = std::string(1, m_device.unit_letter) + ":\\";
    ULARGE_INTEGER available;
    ULARGE_INTEGER total;
    ULARGE_INTEGER free;
    m_result.is_memory_unit = Drives::Link(m_device.unit_letter, m_device.name) && GetDiskFreeSpaceEx(root.c_str(), &available, &total, &free);
    if (m_result.is_memory_unit)
    {
        m_result.letter = m_device.unit_letter;
    }
    else
    {
        Drives::Unlink(m_device.unit_letter);
        Drives::Dismount(m_device.name);
    }
    return m_result.is_memory_unit;
}

void DriveStarter::MountUsb()
{
    m_result.may_start = MountUsbDrive(m_device.port, m_device.slot, m_result.letter) == USB_STARTING;
    m_result.label = (m_result.letter == 0) ? "" : UsbDriveLabel(m_result.letter);
}
