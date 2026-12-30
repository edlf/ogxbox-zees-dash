#ifndef DRIVES_H_
#define DRIVES_H_

#include "external_drives.h"
#include "files.h"
#include <string>
#include <vector>

struct DriveSpace
{
    char letter;
    unsigned long long total;
    unsigned long long free;
};

// The dashboard's own folder, wherever it was started from. D: is the DVD
// drive, like in UnleashX, not the folder.
extern const char HOME_FOLDER[]; // "B:\"

// For what has to last even when the dashboard runs from a disc: its own folder,
// or one on E that may have to be made
std::string LastingFolder();

const int DRIVE_DEVICE_COUNT = 15;

// Drive letters are kernel links the dashboard makes itself, from the screen's
// thread. Other threads can ask which there are.
class Drives
{
  public:
    Drives();

    void MountAll(bool drive_f, bool drive_g);
    // The disc changed or left: forget the old one's files
    void RemountDvd();
    // D: is the DVD drive again, after a launch that failed
    void RestoreDvdLetter() const;

    bool IsMounted(char letter) const;
    ExternalDrives &External()
    {
        return m_external;
    }
    const ExternalDrives &External() const
    {
        return m_external;
    }
    // Every drive that can be opened, D: too
    std::string MountedLetters() const;
    // Partitions and external drives without a file system the dashboard reads
    std::string UnformattedLetters() const;
    // "Memory unit 1A", a USB drive's label, "Not formatted". Empty for the
    // console's own.
    std::string Describe(char letter) const;

    // Hard disk drives that work, without the cache drives if there are two disks:
    // the list would be too long. The DVD drive isn't asked, so a disc can spin down.
    std::vector<DriveSpace> HardDiskSpace() const;
    // All 0 if it isn't known
    DriveSpace Space(char letter) const;

    // Not the DVD drive, C: and the one the dashboard is on
    bool CanFormat(char letter) const;
    // To format it: nothing uses it from here on, until Remount(). False if it's gone.
    bool Release(char letter, ReleasedDrive &released);
    void Remount(const ReleasedDrive &released);

    // "E:\Games\x.xbe" is "\Device\Harddisk0\Partition1\Games\x.xbe".
    // Empty for a letter that isn't mounted, and for external drives: the Xbox
    // can't start a program from those.
    std::string DevicePath(const std::string &path) const;
    // B:\ paths with the letter of the drive they are on, others as they are
    std::string DisplayPath(const std::string &path) const;
    bool RunsFromDvd() const;
    // The running xbe's name, in HOME_FOLDER
    static std::string HomeProgram();

    // Of a partition's device path, 0 if the dashboard has no letter for it
    static char LetterOf(const std::string &device);
    // Points a letter ("\??\D:") at a device path
    static bool Link(char letter, const std::string &device);
    static void Unlink(char letter);
    // The kernel's file system forgets what it knows of the device
    static void Dismount(const std::string &device);

  private:
    enum DriveState
    {
        DRIVE_MISSING,
        DRIVE_UNFORMATTED,
        DRIVE_MOUNTED
    };

    DriveState Mount(int index) const;
    bool HasSecondDisk() const;

    std::string m_home_device; // Folder of the running xbe
    volatile LONG m_states[DRIVE_DEVICE_COUNT];
    ExternalDrives m_external;
};

#endif // DRIVES_H_
