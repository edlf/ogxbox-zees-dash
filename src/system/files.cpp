#include "files.h"
#include "data_disc.h"
#include "fatx_format.h"
#include "file_names.h"
#include "file_stream.h"
#include "path_utils.h"
#include "smc.h"
#include "text_utils.h"
#include "usb_drives.h"
#include "translation.h"
#include <algorithm>

static bool folders_then_names(const FileEntry &a, const FileEntry &b)
{
    if (a.is_folder != b.is_folder)
    {
        return a.is_folder;
    }
    return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
}

static FileEntry to_entry(const WIN32_FIND_DATA &found)
{
    FileEntry entry;
    entry.name = found.cFileName;
    entry.is_folder = (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    entry.size = ((unsigned long long)found.nFileSizeHigh << 32) | found.nFileSizeLow;
    entry.modified = found.ftLastWriteTime;
    return entry;
}

// On a drive the kernel can't read
static bool is_foreign(const std::string &path)
{
    return IsUsbPath(path) || IsOnDataDisc(path);
}

static bool find_foreign_item(const std::string &path, FileEntry &entry)
{
    return IsUsbPath(path) ? FindUsbItem(path, entry) : FindDataDiscItem(path, entry);
}

static bool refuse_disc_change(const std::string &path)
{
    const bool refused = IsOnDataDisc(path);
    if (refused)
    {
        SetLastError(ERROR_WRITE_PROTECT);
    }
    return refused;
}

static bool is_on_disc(const std::string &path)
{
    return IsAbsolutePath(path) && (path[0] == 'D' || path[0] == 'd');
}

// The tray knows, so an empty drive isn't even asked
static bool is_disc_missing()
{
    const TrayState tray = ReadTrayState();
    return tray == TRAY_EMPTY || tray == TRAY_OPEN;
}

static bool list_xbox_folder(const std::string &folder, std::vector<FileEntry> &entries)
{
    if (is_on_disc(folder) && is_disc_missing())
    {
        SetLastError(ERROR_NOT_READY);
        return false;
    }
    if (IsOnDataDisc(folder))
    {
        return ListDataDiscFolder(folder, entries);
    }
    WIN32_FIND_DATA found;
    HANDLE search = FindFirstFile(JoinPath(folder, "*").c_str(), &found);
    if (search == INVALID_HANDLE_VALUE)
    {
        const DWORD error = GetLastError();
        return error == ERROR_FILE_NOT_FOUND || error == ERROR_NO_MORE_FILES;
    }
    do
    {
        const FileEntry entry = to_entry(found);
        if (entry.name != "." && entry.name != "..")
        {
            entries.push_back(entry);
        }
    } while (FindNextFile(search, &found));
    // Anything else and there is more than was read
    const DWORD error = GetLastError();
    FindClose(search);
    SetLastError(error);
    return error == ERROR_NO_MORE_FILES;
}

bool ListFolder(const std::string &folder, std::vector<FileEntry> &entries)
{
    entries.clear();
    const bool listed = IsUsbPath(folder) ? ListUsbFolder(folder, entries) : list_xbox_folder(folder, entries);
    std::sort(entries.begin(), entries.end(), folders_then_names);
    return listed;
}

bool FindItem(const std::string &path, FileEntry &entry)
{
    if (is_foreign(path))
    {
        return find_foreign_item(path, entry);
    }
    WIN32_FIND_DATA found;
    HANDLE search = FindFirstFile(path.c_str(), &found);
    if (search == INVALID_HANDLE_VALUE)
    {
        return false;
    }
    FindClose(search);
    entry = to_entry(found);
    return true;
}

bool FileExists(const std::string &path)
{
    FileEntry entry;
    if (is_foreign(path))
    {
        return find_foreign_item(path, entry) && !entry.is_folder;
    }
    const DWORD attributes = GetFileAttributes(path.c_str());
    return attributes != 0xFFFFFFFF && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool FolderExists(const std::string &path)
{
    FileEntry entry;
    if (is_foreign(path))
    {
        return find_foreign_item(path, entry) && entry.is_folder;
    }
    const DWORD attributes = GetFileAttributes(path.c_str());
    return attributes != 0xFFFFFFFF && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

bool MakeFolder(const std::string &path)
{
    return IsUsbPath(path) ? MakeUsbFolder(path) : !refuse_disc_change(path) && CreateDirectory(path.c_str(), NULL) != FALSE;
}

bool MakeWritable(const std::string &path)
{
    return IsUsbPath(path) ? MakeUsbItemWritable(path) : SetFileAttributes(path.c_str(), FILE_ATTRIBUTE_NORMAL) != FALSE;
}

bool RemoveFile(const std::string &path)
{
    if (IsUsbPath(path))
    {
        MakeWritable(path);
        return RemoveUsbItem(path);
    }
    if (refuse_disc_change(path))
    {
        return false;
    }
    MakeWritable(path);
    return DeleteFile(path.c_str()) != FALSE;
}

bool RemoveEmptyFolder(const std::string &path)
{
    if (IsUsbPath(path))
    {
        MakeUsbItemWritable(path);
        return RemoveUsbItem(path);
    }
    return !refuse_disc_change(path) && RemoveDirectory(path.c_str()) != FALSE;
}

bool RenameItem(const std::string &from, const std::string &to)
{
    if (!EqualsIgnoreCase(from.substr(0, 1), to.substr(0, 1)))
    {
        SetLastError(ERROR_NOT_SAME_DEVICE);
        return false;
    }
    return IsUsbPath(from) ? RenameUsbItem(from, to) : !refuse_disc_change(from) && MoveFile(from.c_str(), to.c_str()) != FALSE;
}

DriveRoom ReadDriveRoom(const std::string &path)
{
    DriveRoom room = {0, 0, 0, false};
    if (IsUsbPath(path))
    {
        return ReadUsbDriveRoom(path[0]);
    }
    const std::string root = path.substr(0, 2) + "\\";
    ULARGE_INTEGER available;
    ULARGE_INTEGER total;
    ULARGE_INTEGER free;
    if (GetDiskFreeSpaceEx(root.c_str(), &available, &total, &free))
    {
        const FatxVolume volume = {total.QuadPart, false};
        room.total = total.QuadPart;
        room.free = free.QuadPart;
        room.cluster_bytes = FatxClusterBytes(volume);
        room.is_free_known = true;
    }
    return room;
}

std::string WhyNotStorable(const std::string &path, unsigned long long size)
{
    const bool is_usb = IsUsbPath(path);
    const std::string name = FileNameOf(path);
    if (!IsDriveRoot(path) && !(is_usb ? IsValidFatName(name) : IsValidFatxName(name)))
    {
        return is_usb ? Translated("The USB drive can't store that name.")
                      : FormatText(Translated("The Xbox can't store that name (at most %d characters, no accents, + or commas)."), (int)FATX_NAME_MAX);
    }
    if (!is_usb && path.size() > XBOX_PATH_MAX)
    {
        return DescribeFileError(ERROR_FILENAME_EXCED_RANGE);
    }
    const bool holds_large_files = is_usb && UsbDriveHoldsLargeFiles(path[0]);
    return (size > FAT_FILE_MAX && !holds_large_files) ? Translated("That drive can't hold files of 4 GB and more.") : "";
}

bool ReadTextFile(const std::string &path, size_t max_size, std::string &text)
{
    FileStream file;
    if (!file.Open(path, FileStream::READ) || file.Size() > max_size)
    {
        return false;
    }
    const DWORD size = (DWORD)file.Size();
    std::vector<char> data(size + 1);
    DWORD read = 0;
    const bool ok = file.Read(&data[0], size, read) && read == size;
    text.assign(&data[0], read);
    return ok;
}

std::string UnsavedTextFile(const std::string &path)
{
    // A longer name than path's might not be possible
    return JoinPath(ParentPath(path), "~saving.tmp");
}

bool WriteTextFile(const std::string &path, const std::string &text)
{
    const std::string temporary = UnsavedTextFile(path);
    FileStream file;
    if (!file.Open(temporary, FileStream::WRITE_NEW))
    {
        return false;
    }
    if (!file.Write(text.data(), (DWORD)text.size()) || !file.Close())
    {
        const DWORD error = GetLastError();
        file.Close();
        RemoveFile(temporary);
        SetLastError(error);
        return false;
    }
    RemoveFile(path);
    return RenameItem(temporary, path);
}

FILETIME ToFileTime(unsigned long long seconds, bool is_local)
{
    const unsigned long long seconds_1601_to_1970 = 11644473600ull;
    ULARGE_INTEGER ticks;
    ticks.QuadPart = (seconds + seconds_1601_to_1970) * 10000000;
    const FILETIME given = {ticks.LowPart, ticks.HighPart};
    FILETIME time = given;
    if (is_local)
    {
        LocalFileTimeToFileTime(&given, &time);
    }
    return time;
}

std::string FormatFileTime(const FILETIME &time)
{
    FILETIME local;
    SYSTEMTIME parts;
    FileTimeToLocalFileTime(&time, &local);
    FileTimeToSystemTime(&local, &parts);
    return FormatText("%04d-%02d-%02d %02d:%02d", parts.wYear, parts.wMonth, parts.wDay, parts.wHour, parts.wMinute);
}

std::string DescribeFolderError(const std::string &folder, DWORD error)
{
    if (is_on_disc(folder) && error == ERROR_NOT_READY)
    {
        return Translated("There is no disc in the drive.");
    }
    return ShownPath(folder) + ": " + DescribeFileError(error);
}

std::string DescribeFileError(DWORD error)
{
    switch (error)
    {
    case ERROR_DISK_FULL:
    case ERROR_HANDLE_DISK_FULL:
        return Translated("The disk is full.");
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
        return Translated("The file or folder wasn't found.");
    case ERROR_ACCESS_DENIED:
        return Translated("Access was denied.");
    case ERROR_WRITE_PROTECT:
        return Translated("The drive is write-protected.");
    case ERROR_SHARING_VIOLATION:
        return Translated("The file is in use.");
    case ERROR_ALREADY_EXISTS:
    case ERROR_FILE_EXISTS:
        return Translated("It already exists.");
    case ERROR_DIR_NOT_EMPTY:
        return Translated("The folder isn't empty.");
    case ERROR_NOT_SAME_DEVICE:
        return Translated("It can't be renamed to another drive.");
    case ERROR_FILENAME_EXCED_RANGE:
        return Translated("The path is too long.");
    case ERROR_NOT_READY:
        return Translated("The drive isn't ready.");
    case ERROR_DEVICE_NOT_CONNECTED:
        return Translated("The drive was taken out.");
    case ERROR_INVALID_NAME:
        return Translated("The name isn't valid.");
    case ERROR_IO_DEVICE:
        return Translated("The drive doesn't answer as it should.");
    case ERROR_DISK_CORRUPT:
        return Translated("The drive's file system is damaged.");
    default:
        return FormatText(Translated("Error %u."), error);
    }
}
