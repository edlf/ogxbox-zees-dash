#include "kernel.h"
#include "console_settings.h"
#include "dashboard_process.h"
#include "drive_folders.h"
#include "pretend_eeprom.h"
#include "tray.h"

// What the dashboard uses of the console's kernel. Disks can't be read by the
// sector: partitions, formatting and Xbox Live accounts say they aren't there.

static const NTSTATUS STATUS_NO_SUCH_DEVICE = (NTSTATUS)0xC000000E;
static const char CLOCK_AHEAD[] = "ClockAhead";

static char g_ProgramPath[] = "\\Device\\Harddisk0\\Partition1\\Apps\\ZeesDash\\default.xbe";
KernelString XeImageFileName = {sizeof(g_ProgramPath) - 1, sizeof(g_ProgramPath), g_ProgramPath};
KernelVersion XboxKrnlVersion = {1, 0, 5838, 1};
KernelHardwareInfo XboxHardwareInfo = {0};
extern const UCHAR XboxHDKey[16] = {0};

// Drives

// "\??\E:"
static char letter_of_link(const KernelString *link)
{
    return link->Buffer[link->Length - 2];
}

NTSTATUS __stdcall IoCreateSymbolicLink(KernelString *link, KernelString *device)
{
    LinkLetter(letter_of_link(link), std::string(device->Buffer, device->Length));
    return 0;
}

NTSTATUS __stdcall IoDeleteSymbolicLink(KernelString *link)
{
    UnlinkLetter(letter_of_link(link));
    return 0;
}

NTSTATUS __stdcall IoDismountVolumeByName(KernelString *)
{
    return 0;
}

NTSTATUS __stdcall NtOpenFile(HANDLE *, ULONG, KernelObject *, KernelStatus *, ULONG, ULONG)
{
    return STATUS_NO_SUCH_DEVICE;
}

NTSTATUS __stdcall NtReadFile(HANDLE, HANDLE, void *, void *, KernelStatus *, void *, ULONG, LARGE_INTEGER *)
{
    return STATUS_NO_SUCH_DEVICE;
}

NTSTATUS __stdcall NtWriteFile(HANDLE, HANDLE, void *, void *, KernelStatus *, void *, ULONG, LARGE_INTEGER *)
{
    return STATUS_NO_SUCH_DEVICE;
}

NTSTATUS __stdcall NtClose(HANDLE)
{
    return 0;
}

// XAPI's, for a memory unit or USB drive
extern "C" NTSTATUS __stdcall MU_CreateDeviceObject(ULONG port, ULONG slot, KernelString *device)
{
    const std::string name = MemoryUnitDevice((int)(port * 2 + slot));
    if (name.size() >= device->MaximumLength)
    {
        return STATUS_NO_SUCH_DEVICE;
    }
    memcpy(device->Buffer, name.c_str(), name.size() + 1);
    device->Length = (USHORT)name.size();
    return 0;
}

extern "C" void __stdcall MU_CloseDeviceObject(ULONG, ULONG)
{
}

// Only Xbox Live accounts are signed and encrypted, and they are outside the drives

void __stdcall XcDESKeyParity(UCHAR *, ULONG)
{
}

void __stdcall XcKeyTable(ULONG, UCHAR *, const UCHAR *)
{
}

void __stdcall XcBlockCryptCBC(ULONG, ULONG size, UCHAR *output, const UCHAR *, UCHAR *, ULONG, UCHAR *)
{
    memset(output, 0, size);
}

BOOLEAN __stdcall MmIsAddressValid(void *)
{
    return FALSE;
}

// The clock: the PC's stays as it is, the dashboard's can be ahead of it

static LONGLONG load_clock_ahead()
{
    LONGLONG ahead = 0;
    return LoadConsoleSetting(CLOCK_AHEAD, &ahead, sizeof(ahead)) ? ahead : 0;
}

static volatile LONGLONG g_ClockAhead = load_clock_ahead();

static LONGLONG pc_clock()
{
    FILETIME now;
    GetSystemTimePreciseAsFileTime(&now);
    return ((LONGLONG)now.dwHighDateTime << 32) | now.dwLowDateTime;
}

NTSTATUS __stdcall NtSetSystemTime(LARGE_INTEGER *time, LARGE_INTEGER *)
{
    const LONGLONG ahead = time->QuadPart - pc_clock();
    InterlockedExchange64(&g_ClockAhead, ahead);
    return SaveConsoleSetting(CLOCK_AHEAD, &ahead, sizeof(ahead)) ? 0 : STATUS_NO_SUCH_DEVICE;
}

void XboxGetSystemTimeAsFileTime(FILETIME *time)
{
    const LONGLONG now = pc_clock() + InterlockedCompareExchange64(&g_ClockAhead, 0, 0);
    time->dwLowDateTime = (DWORD)now;
    time->dwHighDateTime = (DWORD)(now >> 32);
}

void XboxGetLocalTime(SYSTEMTIME *time)
{
    FILETIME now;
    FILETIME local;
    XboxGetSystemTimeAsFileTime(&now);
    FileTimeToLocalFileTime(&now, &local);
    FileTimeToSystemTime(&local, time);
}

// The system controller: power and the tray work, the fan and the temperatures don't change

static const UCHAR SMC_ADDRESS = 0x20;
static const UCHAR SMC_POWER = 0x02;
static const UCHAR SMC_CPU_TEMPERATURE = 0x09;
static const UCHAR SMC_BOARD_TEMPERATURE = 0x0A;
static const UCHAR SMC_TRAY = 0x0C;
static const UCHAR SMC_FAN_SPEED = 0x10;
static const ULONG POWER_OFF = 0x80;
static const ULONG TRAY_STATE_OPEN = 0x10;
static const ULONG TRAY_STATE_EMPTY = 0x40;
static const ULONG TRAY_STATE_HAS_DISC = 0x60;

static volatile bool g_IsTrayOpen = false;

bool IsTrayOpen()
{
    return g_IsTrayOpen;
}

NTSTATUS __stdcall HalReadSMBusValue(UCHAR address, UCHAR command, BOOLEAN, ULONG *value)
{
    if (address == EEPROM_ADDRESS)
    {
        *value = ReadEepromWord(command);
        return 0;
    }
    if (address != SMC_ADDRESS)
    {
        return STATUS_NO_SUCH_DEVICE;
    }
    switch (command)
    {
    case SMC_CPU_TEMPERATURE:
        *value = 45;
        return 0;
    case SMC_BOARD_TEMPERATURE:
        *value = 38;
        return 0;
    case SMC_FAN_SPEED:
        *value = 10; // Of 50
        return 0;
    default:
        return STATUS_NO_SUCH_DEVICE;
    }
}

NTSTATUS __stdcall HalWriteSMBusValue(UCHAR address, UCHAR command, BOOLEAN, ULONG value)
{
    if (address == EEPROM_ADDRESS)
    {
        WriteEepromWord(command, (USHORT)value);
        return 0;
    }
    if (address != SMC_ADDRESS)
    {
        return STATUS_NO_SUCH_DEVICE;
    }
    switch (command)
    {
    case SMC_POWER:
        if (value == POWER_OFF)
        {
            EndDashboard();
        }
        RestartDashboard();
        break;
    case SMC_TRAY:
        g_IsTrayOpen = (value == 0);
        break;
    default:
        break;
    }
    return 0;
}

NTSTATUS __stdcall HalReadSMCTrayState(ULONG *state, ULONG *change_count)
{
    *state = g_IsTrayOpen ? TRAY_STATE_OPEN : IsDiscInDrive() ? TRAY_STATE_HAS_DISC : TRAY_STATE_EMPTY;
    *change_count = 0;
    return 0;
}

void __stdcall HalInitiateShutdown()
{
    EndDashboard();
}
