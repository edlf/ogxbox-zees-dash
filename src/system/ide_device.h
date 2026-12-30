#ifndef IDE_DEVICE_H_
#define IDE_DEVICE_H_

#include "ata_data.h"
#include "raw_device.h"

enum DiskHealth
{
    HEALTH_NOT_REPORTED,
    HEALTH_GOOD,
    HEALTH_FAILING // The disk expects to stop working soon
};

// Asks a hard disk or the DVD drive about itself. Only reads.
class IdeDevice
{
  public:
    bool OpenHardDisk(int disk);
    bool OpenDvdDrive();

    // False if it doesn't answer
    bool ReadIdentity(DriveIdentity &identity);
    // Of a hard disk, those the BIOS can use. 0 if it isn't known.
    unsigned long long BiosSectors()
    {
        return m_device.DiskSectors();
    }
    // For hard disks with DriveIdentity::has_smart
    SmartValues ReadSmart();
    DiskHealth ReadHealth();

  private:
    // The registers of the drive, before a command and after it
    struct Registers
    {
        BYTE features;
        BYTE count;
        BYTE sector;
        BYTE cylinder_low;
        BYTE cylinder_high;
        BYTE drive;
        BYTE command; // Afterwards its status
        BYTE host_sends_data;
    };

    bool Send(Registers &registers, void *data, DWORD size);

    RawDevice m_device;
    BYTE m_identify_command;
    BYTE m_drive;
};

#endif // IDE_DEVICE_H_
