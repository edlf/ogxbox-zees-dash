#ifndef USB_DRIVES_H_
#define USB_DRIVES_H_

// FAT32 and exFAT USB drives, see path_utils.h for their names. The Xbox's kernel doesn't know them,
// so their files only open with these functions; files.h and FileStream choose
// the right ones for a path. From any thread, except mounting and unmounting.
// Those that return false leave GetLastError()'s code.

#include "files.h"
#include "path_utils.h"
#include <string>
#include <vector>

enum UsbMountResult
{
    USB_MOUNTED,
    USB_STARTING,  // Worth trying again in a second
    USB_UNREADABLE // Or all letters are taken
};

// The device in a slot, already open in XAPI
UsbMountResult MountUsbDrive(int port, int slot, char &letter);
void UnmountUsbDrive(char letter);
// Its card was taken out of the reader or swapped. Nothing works until it's
// mounted again.
bool HasUsbDriveLostMedium(char letter);

enum UsbFormat
{
    USB_FORMAT_FAT32,
    USB_FORMAT_EXFAT
};
// 0 if the device can't be read. It's open in XAPI, but not mounted.
unsigned long long ReadUsbDeviceBytes(int port, int slot);
// The device in a slot, open in XAPI but not mounted. All that was on it is gone.
bool FormatUsbDrive(int port, int slot, UsbFormat format);

// Empty if it has none
std::string UsbDriveLabel(char letter);
// The free space isn't known on drives that need all of the file table read for it
DriveRoom ReadUsbDriveRoom(char letter);
// Files of 4 GB and more: exFAT, not FAT32
bool UsbDriveHoldsLargeFiles(char letter);

// In any order
bool ListUsbFolder(const std::string &folder, std::vector<FileEntry> &entries);
bool FindUsbItem(const std::string &path, FileEntry &entry);
bool MakeUsbFolder(const std::string &path);
// A file, or an empty folder
bool RemoveUsbItem(const std::string &path);
bool RenameUsbItem(const std::string &from, const std::string &to);
bool MakeUsbItemWritable(const std::string &path);
void SetUsbItemTime(const std::string &path, const FILETIME &modified);

// An open file
struct UsbFile;
enum UsbOpenMode
{
    USB_OPEN_READ,
    USB_OPEN_NEW, // Emptied if it exists
    USB_OPEN_KEEP // Made if it doesn't
};
// NULL if it failed
UsbFile *OpenUsbFile(const std::string &path, UsbOpenMode mode);
bool ReadUsbFile(UsbFile *file, void *data, DWORD size, DWORD &read);
bool WriteUsbFile(UsbFile *file, const void *data, DWORD size);
bool SeekUsbFile(UsbFile *file, unsigned long long offset);
unsigned long long UsbFileSize(const UsbFile *file);
// The file ends where it was read or written last
bool TruncateUsbFile(UsbFile *file);
// Always frees file. False if the last of it couldn't be written.
bool CloseUsbFile(UsbFile *file);

#endif // USB_DRIVES_H_
