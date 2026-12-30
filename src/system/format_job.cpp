#include "format_job.h"
#include "usb_drives.h"
#include "translation.h"

FormatJob::FormatJob(const ReleasedDrive &drive, FormatKind kind) : m_drive(drive), m_kind(kind)
{
    if (kind != FORMAT_FATX)
    {
        ForbidCancel();
    }
}

void FormatJob::Run()
{
    SetStatus(Translated("Writing the file table..."));
    const bool formatted = (m_kind == FORMAT_FATX) ? FormatAsFatx() : FormatAsFat();
    if (!formatted && Error().empty())
    {
        const std::string reason = IsCancelled() ? Translated("It was cancelled.") : DescribeFileError(GetLastError());
        SetError(Say("%1 The drive isn't formatted now.", reason));
    }
}

bool FormatJob::FormatAsFatx()
{
    // The console's own driver counts no further on external drives
    const unsigned long long external_max = 0xFFFFFFFF;
    if (m_drive.is_external && ReadUsbDeviceBytes(m_drive.port, m_drive.slot) > external_max)
    {
        SetError(Translated("The Xbox's own file system only works up to 4 GB on external drives."));
        return false;
    }
    if (!m_device.Open(m_drive.device))
    {
        SetLastError(ERROR_NOT_READY);
        return false;
    }
    const FatxVolume volume = {m_device.Size(), m_drive.is_external};
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    SetLastError(ERROR_IO_DEVICE);
    return FormatFatx(*this, volume, now.LowPart);
}

bool FormatJob::FormatAsFat()
{
    if (FormatUsbDrive(m_drive.port, m_drive.slot, m_kind == FORMAT_EXFAT ? USB_FORMAT_EXFAT : USB_FORMAT_FAT32))
    {
        return true;
    }
    if (GetLastError() == ERROR_NOT_SUPPORTED)
    {
        SetError(Translated("The drive is too small for that file system."));
    }
    return false;
}

bool FormatJob::Write(uint64_t offset, const void *data, size_t size)
{
    return !IsCancelled() && m_device.Write(offset, data, (DWORD)size);
}

void FormatJob::SetPercent(int percent)
{
    FileTask::SetPercent(percent);
}
