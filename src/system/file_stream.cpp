#include "file_stream.h"
#include "data_disc.h"
#include "files.h"
#include "usb_drives.h"

FileStream::FileStream() : m_handle(INVALID_HANDLE_VALUE), m_usb(NULL), m_disc(NULL), m_sets_modified(false)
{
}

FileStream::~FileStream()
{
    Close();
}

bool FileStream::Open(const std::string &path, Mode mode)
{
    Close();
    m_path = path;
    if (OpenNow(path, mode))
    {
        return true;
    }
    // The file that is replaced may be read-only
    const DWORD error = GetLastError();
    if (mode == WRITE_NEW && error == ERROR_ACCESS_DENIED && MakeWritable(path))
    {
        return OpenNow(path, mode);
    }
    SetLastError(error);
    return false;
}

bool FileStream::OpenNow(const std::string &path, Mode mode)
{
    if (IsUsbPath(path))
    {
        m_usb = OpenUsbFile(path, mode == READ ? USB_OPEN_READ : mode == WRITE_NEW ? USB_OPEN_NEW : USB_OPEN_KEEP);
        return m_usb != NULL;
    }
    if (IsOnDataDisc(path))
    {
        m_disc = (mode == READ) ? OpenDataDiscFile(path) : NULL;
        if (mode != READ)
        {
            SetLastError(ERROR_WRITE_PROTECT);
        }
        return m_disc != NULL;
    }
    const DWORD access = (mode == READ) ? GENERIC_READ : GENERIC_WRITE;
    const DWORD creation = (mode == READ) ? OPEN_EXISTING : (mode == WRITE_NEW) ? CREATE_ALWAYS : OPEN_ALWAYS;
    m_handle = CreateFile(path.c_str(), access, (mode == READ) ? FILE_SHARE_READ : 0, NULL, creation, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    return m_handle != INVALID_HANDLE_VALUE;
}

bool FileStream::Read(void *data, DWORD size, DWORD &read)
{
    read = 0;
    if (m_disc != NULL)
    {
        return ReadDataDiscFile(m_disc, data, size, read);
    }
    return (m_usb != NULL) ? ReadUsbFile(m_usb, data, size, read) : ReadFile(m_handle, data, size, &read, NULL) != FALSE;
}

bool FileStream::Write(const void *data, DWORD size)
{
    if (m_usb != NULL)
    {
        return WriteUsbFile(m_usb, data, size);
    }
    DWORD written = 0;
    if (!WriteFile(m_handle, data, size, &written, NULL))
    {
        return false;
    }
    SetLastError(written == size ? NO_ERROR : ERROR_DISK_FULL);
    return written == size;
}

bool FileStream::Seek(unsigned long long offset)
{
    if (m_usb != NULL)
    {
        return SeekUsbFile(m_usb, offset);
    }
    if (m_disc != NULL)
    {
        SeekDataDiscFile(m_disc, offset);
        return true;
    }
    LONG high = (LONG)(offset >> 32);
    SetLastError(NO_ERROR);
    return SetFilePointer(m_handle, (LONG)offset, &high, FILE_BEGIN) != 0xFFFFFFFF || GetLastError() == NO_ERROR;
}

unsigned long long FileStream::Size() const
{
    if (m_usb != NULL)
    {
        return UsbFileSize(m_usb);
    }
    if (m_disc != NULL)
    {
        return DataDiscFileSize(m_disc);
    }
    DWORD high = 0;
    const DWORD low = GetFileSize(m_handle, &high);
    return ((unsigned long long)high << 32) | low;
}

bool FileStream::Truncate()
{
    return (m_usb != NULL) ? TruncateUsbFile(m_usb) : SetEndOfFile(m_handle) != FALSE;
}

void FileStream::SetModifiedTime(const FILETIME &modified)
{
    m_modified = modified;
    m_sets_modified = true;
}

bool FileStream::Close()
{
    bool ok = true;
    if (m_usb != NULL)
    {
        ok = CloseUsbFile(m_usb);
        m_usb = NULL;
        if (ok && m_sets_modified)
        {
            SetUsbItemTime(m_path, m_modified);
        }
    }
    else if (m_disc != NULL)
    {
        CloseDataDiscFile(m_disc);
        m_disc = NULL;
    }
    else if (m_handle != INVALID_HANDLE_VALUE)
    {
        if (m_sets_modified)
        {
            SetFileTime(m_handle, NULL, NULL, &m_modified);
        }
        CloseHandle(m_handle);
        m_handle = INVALID_HANDLE_VALUE;
    }
    m_sets_modified = false;
    return ok;
}
