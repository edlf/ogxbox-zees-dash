#ifndef DRIVE_STARTER_H_
#define DRIVE_STARTER_H_

#include <xtl.h>
#include <string>

// A memory unit or USB drive in a controller, already open in XAPI
struct PluggedDevice
{
    std::string name; // Kernel path
    int port;
    int slot;
    char unit_letter; // It gets this if it's a memory unit
};

struct StartedDrive
{
    char letter;    // 0 if it can't be read
    bool may_start; // It wasn't ready yet
    bool is_memory_unit;
    std::string label; // A USB drive's, empty if it has none
};

// Mounts a device on a thread: one that spins up, or is broken, takes seconds
// to answer.
class DriveStarter
{
  public:
    DriveStarter();
    ~DriveStarter();

    void Begin(const PluggedDevice &device);
    // From Begin() to Finish()
    bool IsRunning() const
    {
        return m_thread != NULL;
    }
    bool IsDone() const;
    // Waits for it
    const StartedDrive &Finish();

  private:
    DriveStarter(const DriveStarter &);
    DriveStarter &operator=(const DriveStarter &);

    static DWORD WINAPI StartThread(LPVOID starter);
    void Start();
    bool MountMemoryUnit();
    void MountUsb();

    PluggedDevice m_device;
    StartedDrive m_result;
    HANDLE m_thread; // NULL when nothing is started
};

#endif // DRIVE_STARTER_H_
