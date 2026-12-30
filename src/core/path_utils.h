#ifndef PATH_UTILS_H_
#define PATH_UTILS_H_

// Xbox paths ("E:\Games\Halo") and the FTP paths they are served as
// ("/E/Games/Halo"). No XDK headers.

#include <string>

// Longest file name FATX holds
const size_t FATX_NAME_MAX = 42;
// XAPI refuses longer paths
const size_t XBOX_PATH_MAX = 250;

// USB drives are "usb0" to "usb7" to the user. Inside, their paths have a letter
// like any other drive's: P: to W:, which the kernel knows nothing about.
const char FIRST_USB_LETTER = 'P';
const int USB_DRIVE_COUNT = 8; // As many as there are slots
bool IsUsbPath(const std::string &path);
// A second hard disk's partitions are "hdd1-C", "hdd1-E" and so on to the user.
// Inside, "letters" that are left stand for them: 1 to 7, in this order.
const char SECOND_DISK_PARTITIONS[] = "CEFGXYZ";
const char FIRST_SECOND_DISK_LETTER = '1';
bool IsSecondDiskLetter(char letter);
// "E", "usb0" for P, "hdd1-C" for 1
std::string DriveName(char letter);
// "usb0:\Games" for "P:\Games", "hdd1-C:\Games" for "1:\Games", others as they are
std::string ShownPath(const std::string &path);
// As it's written in Config.json: "usb0:/Games"
std::string ConfigPath(const std::string &path);

// Slashes become single backslashes; a bare drive gets its backslash
// ("E:" is "E:\"), other trailing backslashes go. "usb0:\Games" is "P:\Games".
std::string NormalizePath(const std::string &path);
std::string JoinPath(const std::string &folder, const std::string &name);
// "E:\Games" is in "E:\"; a drive is in "" (the list of drives)
std::string ParentPath(const std::string &path);
std::string FileNameOf(const std::string &path);
// Lower case, without the dot
std::string ExtensionOf(const std::string &path);
bool IsDriveRoot(const std::string &path);
// The upper case letter for "F", "F:/" or "usb0". 0 for anything that isn't a whole drive.
char ParseDrive(const std::string &text);
// Has a drive letter, so it doesn't depend on the dashboard's own folder
bool IsAbsolutePath(const std::string &path);
// path is folder, or somewhere under it
bool IsSameOrInside(const std::string &path, const std::string &folder);
// FATX can store it as it is: length, characters, not "." or ".."
bool IsValidFatxName(const std::string &name);

// The absolute FTP path argument means from current: "..", "." and doubled
// slashes resolved, never above "/"
std::string ResolveFtpPath(const std::string &current, const std::string &argument);
// "/E/Games" is "E:\Games". Empty for "/", which has no Xbox path, and for
// anything whose first part isn't a drive's name.
std::string FtpToXboxPath(const std::string &ftp_path);

#endif // PATH_UTILS_H_
