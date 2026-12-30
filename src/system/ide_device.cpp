#include "ide_device.h"
#include "text_utils.h"
#include <string.h>

static const DWORD IDE_PASS_THROUGH = 0x4D028; // IOCTL_IDE_PASS_THROUGH

static const BYTE COMMAND_IDENTIFY = 0xEC;
static const BYTE COMMAND_IDENTIFY_PACKET = 0xA1;
static const BYTE COMMAND_SMART = 0xB0;
static const BYTE SMART_READ_DATA = 0xD0;
static const BYTE SMART_RETURN_STATUS = 0xDA;

static const BYTE DRIVE_FIRST = 0xA0;
static const BYTE DRIVE_SECOND = 0xB0;
static const BYTE STATUS_FAILED = 0x01;

bool IdeDevice::OpenHardDisk(int disk)
{
    m_identify_command = COMMAND_IDENTIFY;
    m_drive = (disk == 0) ? DRIVE_FIRST : DRIVE_SECOND;
    return m_device.Open(FormatText("\\Device\\Harddisk%d\\Partition0", disk));
}

bool IdeDevice::OpenDvdDrive()
{
    m_identify_command = COMMAND_IDENTIFY_PACKET;
    m_drive = DRIVE_SECOND;
    return m_device.OpenReadOnly("\\Device\\CdRom0");
}

bool IdeDevice::Send(Registers &registers, void *data, DWORD size)
{
    struct Request
    {
        Registers registers;
        DWORD size;
        void *data;
    };
    Request request = {registers, size, data};
    request.registers.drive = m_drive;
    const bool sent = m_device.Control(IDE_PASS_THROUGH, &request, sizeof(request), &request, sizeof(request));
    registers = request.registers;
    return sent && (registers.command & STATUS_FAILED) == 0;
}

bool IdeDevice::ReadIdentity(DriveIdentity &identity)
{
    unsigned char data[ATA_DATA_BYTES];
    memset(data, 0, sizeof(data));
    Registers registers = {0, 1, 0, 0, 0, 0, m_identify_command, FALSE};
    const bool answered = Send(registers, data, sizeof(data));
    identity = ReadDriveIdentity(data);
    return answered && !identity.model.empty();
}

// What SMART commands have in the cylinder registers. A failing disk answers with
// other values there.
static const BYTE SMART_LOW = 0x4F;
static const BYTE SMART_HIGH = 0xC2;
static const BYTE SMART_FAILING_LOW = 0xF4;
static const BYTE SMART_FAILING_HIGH = 0x2C;

SmartValues IdeDevice::ReadSmart()
{
    unsigned char data[ATA_DATA_BYTES];
    memset(data, 0, sizeof(data));
    Registers registers = {SMART_READ_DATA, 1, 0, SMART_LOW, SMART_HIGH, 0, COMMAND_SMART, FALSE};
    return Send(registers, data, sizeof(data)) ? ReadSmartValues(data) : NO_SMART_VALUES;
}

DiskHealth IdeDevice::ReadHealth()
{
    Registers registers = {SMART_RETURN_STATUS, 0, 0, SMART_LOW, SMART_HIGH, 0, COMMAND_SMART, FALSE};
    if (!Send(registers, NULL, 0))
    {
        return HEALTH_NOT_REPORTED;
    }
    const bool is_failing = registers.cylinder_low == SMART_FAILING_LOW && registers.cylinder_high == SMART_FAILING_HIGH;
    const bool is_good = registers.cylinder_low == SMART_LOW && registers.cylinder_high == SMART_HIGH;
    return is_failing ? HEALTH_FAILING : is_good ? HEALTH_GOOD : HEALTH_NOT_REPORTED;
}
