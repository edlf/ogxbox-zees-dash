#ifndef DRIVE_FOLDERS_H_
#define DRIVE_FOLDERS_H_

// The console's drives are folders in Drives, next to the program: Drives\E is
// E:. Memory units are Drives\H to Drives\O, and Drives\H.img to Drives\O.img
// are USB drives in the same places. Drives\D is the disc, if there is
// something in it.

#include <string>

const int EXTERNAL_PLACES = 8;

// The Drives folder
const std::string &DrivesFolder();
// Those every console has, and the dashboard's own with a default.xbe
void MakeDriveFolders();

// "\Device\Harddisk0\Partition1\Apps" as a path on the PC. Empty for a drive
// that isn't there, or one that would leave its folder.
std::string PcPathOfDevice(const std::string &device_path);
// "E:\Apps", for the letters that are linked now
std::string PcPath(const std::string &path);
// "E:\Apps" as "\Device\Harddisk0\Partition1\Apps"
std::string DevicePathOf(const std::string &path);
void LinkLetter(char letter, const std::string &device);
void UnlinkLetter(char letter);

// index is twice the controller port plus the slot
std::string MemoryUnitDevice(int index);
std::string MemoryUnitFolder(int index);
std::string UsbImageFile(int index);

bool IsPcFolder(const std::string &pc_path);
bool IsPcFile(const std::string &pc_path);
bool IsDiscInDrive();

#endif // DRIVE_FOLDERS_H_
