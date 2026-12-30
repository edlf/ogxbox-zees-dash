#ifndef FILES_H_
#define FILES_H_

#include "drive_room.h"
#include <xtl.h>
#include <string>
#include <vector>

struct FileEntry
{
    std::string name;
    bool is_folder;
    unsigned long long size;
    FILETIME modified;
    bool is_link; // Only on FTP servers: to a file or a folder that is somewhere else
};

// These work on every drive, FAT32 and exFAT ones and discs written with a PC
// too. Those that return false leave GetLastError()'s code.

// Folders first, then by name. False if the folder can't be read.
bool ListFolder(const std::string &folder, std::vector<FileEntry> &entries);
// Not a drive's root
bool FindItem(const std::string &path, FileEntry &entry);
bool FileExists(const std::string &path);
bool FolderExists(const std::string &path);
bool MakeFolder(const std::string &path);
// So it can be written or deleted. False if it isn't there.
bool MakeWritable(const std::string &path);
bool RemoveFile(const std::string &path);
bool RemoveEmptyFolder(const std::string &path);
// Within a drive, onto a name that isn't taken
bool RenameItem(const std::string &from, const std::string &to);

// Of path's drive, all 0 if it can't be read
DriveRoom ReadDriveRoom(const std::string &path);

// Why path's drive can't hold a file or folder with its name, or one that
// large. Empty if it can.
std::string WhyNotStorable(const std::string &path, unsigned long long size);

// False if it can't be read or is longer than max_size
bool ReadTextFile(const std::string &path, size_t max_size, std::string &text);
// Through a temporary file, so a failed write leaves the old one
bool WriteTextFile(const std::string &path, const std::string &text);
// Where WriteTextFile() writes it first. After a power cut the text can be there,
// and nothing at path.
std::string UnsavedTextFile(const std::string &path);

// Local time, "2026-12-28 13:05"
std::string FormatFileTime(const FILETIME &time);

// Seconds since 1970, or in local time since 1970 there
FILETIME ToFileTime(unsigned long long seconds, bool is_local);

// "The disk is full." and so on, for a GetLastError() code
std::string DescribeFileError(DWORD error);
// For a folder ListFolder() couldn't read: with its path, or that there is no disc
std::string DescribeFolderError(const std::string &folder, DWORD error);

#endif // FILES_H_
