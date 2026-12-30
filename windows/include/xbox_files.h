#ifndef XBOX_FILES_H_
#define XBOX_FILES_H_

// Windows' file functions with the Xbox's paths: "E:\Games" is a folder in
// Drives (see drive_folders.h), never the PC's own E:. The clock is the
// console's too, see NtSetSystemTime().

#include <windows.h>

HANDLE XboxCreateFile(LPCSTR path, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE like);
HANDLE XboxFindFirstFile(LPCSTR path, WIN32_FIND_DATAA *found);
DWORD XboxGetFileAttributes(LPCSTR path);
BOOL XboxSetFileAttributes(LPCSTR path, DWORD attributes);
BOOL XboxCreateDirectory(LPCSTR path, LPSECURITY_ATTRIBUTES security);
BOOL XboxRemoveDirectory(LPCSTR path);
BOOL XboxDeleteFile(LPCSTR path);
BOOL XboxMoveFile(LPCSTR from, LPCSTR to);
BOOL XboxGetDiskFreeSpaceEx(LPCSTR root, ULARGE_INTEGER *available, ULARGE_INTEGER *total, ULARGE_INTEGER *free);
void XboxGetLocalTime(SYSTEMTIME *time);
void XboxGetSystemTimeAsFileTime(FILETIME *time);

#undef CreateFile
#undef FindFirstFile
#undef GetFileAttributes
#undef SetFileAttributes
#undef CreateDirectory
#undef RemoveDirectory
#undef DeleteFile
#undef MoveFile
#undef GetDiskFreeSpaceEx
#define CreateFile XboxCreateFile
#define FindFirstFile XboxFindFirstFile
#define GetFileAttributes XboxGetFileAttributes
#define SetFileAttributes XboxSetFileAttributes
#define CreateDirectory XboxCreateDirectory
#define RemoveDirectory XboxRemoveDirectory
#define DeleteFile XboxDeleteFile
#define MoveFile XboxMoveFile
#define GetDiskFreeSpaceEx XboxGetDiskFreeSpaceEx
#define GetLocalTime XboxGetLocalTime
#define GetSystemTimeAsFileTime XboxGetSystemTimeAsFileTime

#endif // XBOX_FILES_H_
