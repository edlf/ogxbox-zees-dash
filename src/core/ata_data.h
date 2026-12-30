#ifndef ATA_DATA_H_
#define ATA_DATA_H_

// What hard disks and DVD drives tell about themselves. No XDK headers.

#include <stdint.h>
#include <string>

const int ATA_DATA_BYTES = 512; // Of every answer

enum DiskLock
{
    LOCK_IMPOSSIBLE,
    LOCK_OFF,
    LOCK_ON
};

enum IdeCable
{
    CABLE_NOT_REPORTED,
    CABLE_40_WIRES,
    CABLE_80_WIRES
};

struct DriveIdentity
{
    std::string model;
    std::string serial;
    std::string firmware;
    // The rest only means something for hard disks
    uint64_t sectors; // Whatever the BIOS can use of them
    unsigned int physical_sector_bytes;
    unsigned int rotation_rate; // Per minute, 1 for an SSD, 0 if it isn't reported
    bool has_smart;             // And it's on
    DiskLock lock;
    int ultra_dma;         // The mode in use, -1 for none
    int fastest_ultra_dma; // The drive's best, -1 for none
    IdeCable cable;
};

// From the answer to IDENTIFY DEVICE, or IDENTIFY PACKET DEVICE for a DVD drive
DriveIdentity ReadDriveIdentity(const unsigned char *data);

// Each is -1 if the disk doesn't count it
struct SmartValues
{
    int temperature; // Celsius
    int64_t hours_on;
    int64_t times_started;
    int64_t replaced_sectors;
    int64_t unreadable_sectors;
};

const SmartValues NO_SMART_VALUES = {-1, -1, -1, -1, -1};

// From the answer to SMART READ DATA
SmartValues ReadSmartValues(const unsigned char *data);

#endif // ATA_DATA_H_
