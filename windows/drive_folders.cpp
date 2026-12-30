#include "drive_folders.h"
#include "pretend_xbe.h"
#include <windows.h>
#include <map>
#include <mutex>
#include <shlwapi.h>

struct DriveFolder
{
    const char *device;
    const char *folder;
    bool is_always_there;
};

static const DriveFolder g_DriveFolders[] = {
    {"\\Device\\Harddisk0\\Partition2", "C", true},
    {"\\Device\\Harddisk0\\Partition1", "E", true},
    {"\\Device\\Harddisk0\\Partition6", "F", true},
    {"\\Device\\Harddisk0\\Partition7", "G", false},
    {"\\Device\\Harddisk0\\Partition3", "X", true},
    {"\\Device\\Harddisk0\\Partition4", "Y", true},
    {"\\Device\\Harddisk0\\Partition5", "Z", true},
    {"\\Device\\Cdrom0", "D", true},
    {"\\Device\\Harddisk1\\Partition2", "hdd1-C", false},
    {"\\Device\\Harddisk1\\Partition1", "hdd1-E", false},
    {"\\Device\\Harddisk1\\Partition6", "hdd1-F", false},
    {"\\Device\\Harddisk1\\Partition7", "hdd1-G", false},
    {"\\Device\\Harddisk1\\Partition3", "hdd1-X", false},
    {"\\Device\\Harddisk1\\Partition4", "hdd1-Y", false},
    {"\\Device\\Harddisk1\\Partition5", "hdd1-Z", false},
};

static const char MEMORY_UNIT_DEVICE[] = "\\Device\\MU_";
static const char FIRST_EXTERNAL_LETTER = 'H';

static std::mutex g_LinksLock;
static std::map<char, std::string> g_Links; // Letters to devices

static std::string find_drives_folder()
{
    char program[MAX_PATH] = "";
    GetModuleFileNameA(NULL, program, sizeof(program));
    const std::string path = program;
    return path.substr(0, path.rfind('\\') + 1) + "Drives";
}

const std::string &DrivesFolder()
{
    static const std::string folder = find_drives_folder();
    return folder;
}

static std::string folder_in_drives(const std::string &name)
{
    return DrivesFolder() + "\\" + name;
}

bool IsPcFolder(const std::string &pc_path)
{
    const DWORD attributes = GetFileAttributesA(pc_path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

bool IsPcFile(const std::string &pc_path)
{
    const DWORD attributes = GetFileAttributesA(pc_path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

void MakeDriveFolders()
{
    CreateDirectoryA(DrivesFolder().c_str(), NULL);
    for (const DriveFolder &drive : g_DriveFolders)
    {
        if (drive.is_always_there)
        {
            CreateDirectoryA(folder_in_drives(drive.folder).c_str(), NULL);
        }
    }
    CreateDirectoryA(folder_in_drives("E\\Apps").c_str(), NULL);
    CreateDirectoryA(folder_in_drives("E\\Apps\\ZeesDash").c_str(), NULL);
    WritePretendXbe(folder_in_drives("E\\Apps\\ZeesDash\\default.xbe"));
}

std::string MemoryUnitDevice(int index)
{
    return MEMORY_UNIT_DEVICE + std::to_string(index);
}

std::string MemoryUnitFolder(int index)
{
    return folder_in_drives(std::string(1, (char)(FIRST_EXTERNAL_LETTER + index)));
}

std::string UsbImageFile(int index)
{
    return MemoryUnitFolder(index) + ".img";
}

// What is left of path after start: "" or "\...". False if it doesn't begin with it.
static bool take_start(const std::string &path, const std::string &start, std::string &rest)
{
    if (_strnicmp(path.c_str(), start.c_str(), start.size()) != 0 || (path.size() > start.size() && path[start.size()] != '\\'))
    {
        return false;
    }
    rest = path.substr(start.size());
    return true;
}

// "..", a drive or a stream could lead out of the drive's folder
static bool stays_inside(const std::string &rest)
{
    const std::string closed = rest + "\\";
    return closed.find("\\..\\") == std::string::npos && rest.find(':') == std::string::npos && rest.find('/') == std::string::npos;
}

// Empty if there is no such device
static std::string folder_of_device(const std::string &device_path, std::string &rest)
{
    for (const DriveFolder &drive : g_DriveFolders)
    {
        if (take_start(device_path, drive.device, rest))
        {
            return folder_in_drives(drive.folder);
        }
    }
    for (int i = 0; i < EXTERNAL_PLACES; i++)
    {
        if (take_start(device_path, MemoryUnitDevice(i), rest))
        {
            return MemoryUnitFolder(i);
        }
    }
    return "";
}

std::string PcPathOfDevice(const std::string &device_path)
{
    std::string rest;
    const std::string folder = folder_of_device(device_path, rest);
    if (folder.empty() || !stays_inside(rest) || !IsPcFolder(folder))
    {
        return "";
    }
    return folder + (rest.empty() ? "\\" : rest);
}

std::string DevicePathOf(const std::string &path)
{
    if (path.size() < 2 || path[1] != ':')
    {
        return "";
    }
    const std::lock_guard<std::mutex> lock(g_LinksLock);
    const std::map<char, std::string>::const_iterator link = g_Links.find((char)toupper((unsigned char)path[0]));
    return (link == g_Links.end()) ? "" : link->second + path.substr(2);
}

std::string PcPath(const std::string &path)
{
    return PcPathOfDevice(DevicePathOf(path));
}

void LinkLetter(char letter, const std::string &device)
{
    const std::lock_guard<std::mutex> lock(g_LinksLock);
    g_Links[letter] = device;
}

void UnlinkLetter(char letter)
{
    const std::lock_guard<std::mutex> lock(g_LinksLock);
    g_Links.erase(letter);
}

bool IsDiscInDrive()
{
    const std::string disc = folder_in_drives("D");
    return IsPcFolder(disc) && !PathIsDirectoryEmptyA(disc.c_str());
}
