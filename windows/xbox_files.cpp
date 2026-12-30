#include "drive_folders.h"
#include "tray.h"
#include <windows.h>

// False, with an error code, if there is no such drive
static bool find_pc_path(LPCSTR path, std::string &pc_path)
{
    const bool is_on_disc = _strnicmp(DevicePathOf(path).c_str(), "\\Device\\Cdrom0", 14) == 0;
    pc_path = (is_on_disc && IsTrayOpen()) ? "" : PcPath(path);
    if (pc_path.empty())
    {
        SetLastError(is_on_disc ? ERROR_NOT_READY : ERROR_PATH_NOT_FOUND);
        return false;
    }
    return true;
}

HANDLE XboxCreateFile(LPCSTR path, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE like)
{
    std::string pc_path;
    return find_pc_path(path, pc_path) ? CreateFileA(pc_path.c_str(), access, share, security, creation, flags, like) : INVALID_HANDLE_VALUE;
}

HANDLE XboxFindFirstFile(LPCSTR path, WIN32_FIND_DATAA *found)
{
    std::string pc_path;
    return find_pc_path(path, pc_path) ? FindFirstFileA(pc_path.c_str(), found) : INVALID_HANDLE_VALUE;
}

DWORD XboxGetFileAttributes(LPCSTR path)
{
    std::string pc_path;
    return find_pc_path(path, pc_path) ? GetFileAttributesA(pc_path.c_str()) : INVALID_FILE_ATTRIBUTES;
}

BOOL XboxSetFileAttributes(LPCSTR path, DWORD attributes)
{
    std::string pc_path;
    return find_pc_path(path, pc_path) && SetFileAttributesA(pc_path.c_str(), attributes);
}

BOOL XboxCreateDirectory(LPCSTR path, LPSECURITY_ATTRIBUTES security)
{
    std::string pc_path;
    return find_pc_path(path, pc_path) && CreateDirectoryA(pc_path.c_str(), security);
}

BOOL XboxRemoveDirectory(LPCSTR path)
{
    std::string pc_path;
    return find_pc_path(path, pc_path) && RemoveDirectoryA(pc_path.c_str());
}

BOOL XboxDeleteFile(LPCSTR path)
{
    std::string pc_path;
    return find_pc_path(path, pc_path) && DeleteFileA(pc_path.c_str());
}

BOOL XboxMoveFile(LPCSTR from, LPCSTR to)
{
    std::string pc_from;
    std::string pc_to;
    return find_pc_path(from, pc_from) && find_pc_path(to, pc_to) && MoveFileA(pc_from.c_str(), pc_to.c_str());
}

BOOL XboxGetDiskFreeSpaceEx(LPCSTR root, ULARGE_INTEGER *available, ULARGE_INTEGER *total, ULARGE_INTEGER *free)
{
    std::string pc_path;
    return find_pc_path(root, pc_path) && GetDiskFreeSpaceExA(pc_path.c_str(), available, total, free);
}
