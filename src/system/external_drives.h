#ifndef EXTERNAL_DRIVES_H_
#define EXTERNAL_DRIVES_H_

#include "drive_starter.h"
#include <xtl.h>
#include <string>
#include <vector>

const int EXTERNAL_SLOTS = 8; // Two in each controller

// After a question about a drive, if its Version() isn't the one from before
const char DRIVES_CHANGED_PROBLEM[] = "A drive was plugged in or pulled out meanwhile, so nothing was changed. Try it again.";

struct ExternalDrive
{
    char letter;
    bool is_memory_unit; // Otherwise a USB drive
    int port;
    int slot;
    std::string name; // "Memory unit 1A", "KINGSTON"
};

// A drive that was let go of, so it can be formatted
struct ReleasedDrive
{
    std::string device; // Kernel path
    bool is_external;
    int port;
    int slot;
};

// The memory units and USB drives in the controllers and their ports. A memory
// unit has UnleashX's letter for its slot, H: to O:, not XMountMU()'s: those
// start at F:, a hard disk drive here. USB drives are usb0 to usb7.
class ExternalDrives
{
  public:
    ExternalDrives();

    // Mounts what came, which takes until a later call, and unmounts what went.
    // From the screen's thread, after XInitDevices().
    void Update();
    // Another number whenever Update() mounted or unmounted something
    int Version() const
    {
        return m_version;
    }
    // The ones that can be read
    std::vector<ExternalDrive> Mounted() const;
    // NULL if letter isn't one of them
    const ExternalDrive *Find(char letter) const;

    // From any thread
    bool IsMounted(char letter) const;
    // Also one that can't be read
    bool IsExternal(char letter) const;
    // "1A" for an external one's slot
    std::string PortName(char letter) const;

    // The slots with something in them that can't be read. In the letters that
    // memory units there would have.
    std::string UnreadableLetters() const;
    // From here on nothing uses it, until it's opened again. Works with
    // unreadable ones too. False if there is none.
    bool Release(char letter, ReleasedDrive &released);
    // Waits until it can be used
    void Reopen(const ReleasedDrive &released);

    // The memory unit's file system forgets what it knows and lets go of the
    // unit, until the next file is opened. Gives the device's kernel path, empty
    // if there is none.
    std::string Dismount(char letter) const;

  private:
    struct Slot
    {
        std::string device; // Kernel path, empty when nothing is open
        ExternalDrive drive;
        volatile char letter; // 0 if it can't be read (yet)
        DriveStarter starter;
        int tries_left; // 0 when it's known what is in it
        DWORD next_try;
    };

    ExternalDrives(const ExternalDrives &);
    ExternalDrives &operator=(const ExternalDrives &);

    void Open(int index);
    void Close(int index);
    void Unmount(int index);
    // For the device that is open there
    void UpdateSlot(int index);
    void Start(int index);
    // What the starter found. Waits for it.
    void ShowStarted(int index);
    int IndexOf(char letter) const;
    // Unreadable ones too, -1 if there is none
    int IndexOfAny(char letter) const;
    bool IsUnreadable(int index) const;

    Slot m_slots[EXTERNAL_SLOTS];
    bool m_started;
    int m_version;
};

#endif // EXTERNAL_DRIVES_H_
