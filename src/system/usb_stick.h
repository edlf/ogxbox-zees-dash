#ifndef USB_STICK_H_
#define USB_STICK_H_

#include <xtl.h>

struct UsbCommand;

// A USB mass storage device, read and written by the sector. XAPI finds it and
// opens it as a memory unit, but its driver stops at 4 GB, so the commands are
// sent from here. One command at a time: callers lock it.
class UsbStick
{
  public:
    enum State
    {
        READY,
        STARTING, // Worth trying again in a second: a disk spins up, or a reader has no card
        UNUSABLE
    };

    UsbStick();

    // The device in a controller port and slot, after MU_CreateDeviceObject()
    void Attach(int port, int slot);
    State Start();
    bool IsPresent() const;
    // The card in the reader isn't the one from Start() any more. Nothing works
    // until the next Start().
    bool HasLostMedium() const
    {
        return m_has_lost_medium;
    }

    bool Read(unsigned long long sector, unsigned int count, void *data);
    bool Write(unsigned long long sector, unsigned int count, const void *data);
    // Everything written is on the medium when this returns
    bool Flush();

    unsigned int SectorSize() const
    {
        return m_sector_size;
    }
    unsigned long long SectorCount() const
    {
        return m_sector_count;
    }
    // A write was refused because of the device's switch
    bool IsWriteProtected() const
    {
        return m_write_protected;
    }

  private:
    enum Result
    {
        COMMAND_DONE,
        COMMAND_REFUSED, // Its sense data says why
        COMMAND_BROKEN   // The device was reset, or is gone
    };

    Result Run(const UsbCommand &command);
    bool RunWithRetries(const UsbCommand &command);
    bool ReadStatus(bool &refused);
    bool ReadSense(int &key, int &code);
    // Why the last command was refused, as a sense key. -1 if it isn't known.
    int ReadRefusal();
    bool ReadCapacity();
    bool Transfer(bool in, void *data, DWORD size, DWORD timeout_ms, bool &stalled);
    bool Control(int type, int request, int index);
    bool ClearHalt(bool in);
    void Recover();
    bool MoveSectors(bool in, unsigned long long sector, unsigned int count, unsigned char *data);

    int m_unit; // In XAPI's table
    DWORD m_tag;
    unsigned int m_sector_size;
    unsigned long long m_sector_count;
    bool m_write_protected;
    bool m_has_lost_medium;
};

#endif // USB_STICK_H_
