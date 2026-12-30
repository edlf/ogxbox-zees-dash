#include "external_drives.h"
#include "drives.h"
#include "kernel.h"
#include "usb_drives.h"
#include "translation.h"

static const char FIRST_UNIT_LETTER = 'H';
static const int SLOTS_PER_PORT = 2;
static const size_t DEVICE_NAME_MAX = 64;
// A disk can take a while to spin up
static const int USB_TRIES = 15;
static const DWORD USB_RETRY_MS = 1000;

// Inside XAPI's library: what XMountMU() uses. It takes any USB mass storage
// device for a memory unit.
extern "C" NTSTATUS __stdcall MU_CreateDeviceObject(ULONG port, ULONG slot, KernelString *device);
extern "C" void __stdcall MU_CloseDeviceObject(ULONG port, ULONG slot);

static DWORD slot_mask(int index)
{
    return 1 << (index / SLOTS_PER_PORT + ((index % SLOTS_PER_PORT == XDEVICE_TOP_SLOT) ? 0 : 16));
}

static std::string port_name(int index)
{
    return std::string(1, (char)('1' + index / SLOTS_PER_PORT)) + (char)('A' + index % SLOTS_PER_PORT);
}

ExternalDrives::ExternalDrives() : m_started(false), m_version(0)
{
    for (int i = 0; i < EXTERNAL_SLOTS; i++)
    {
        m_slots[i].letter = 0;
        m_slots[i].tries_left = 0;
        m_slots[i].next_try = 0;
        m_slots[i].drive.letter = 0;
        m_slots[i].drive.is_memory_unit = false;
        m_slots[i].drive.port = i / SLOTS_PER_PORT;
        m_slots[i].drive.slot = i % SLOTS_PER_PORT;
    }
}

void ExternalDrives::Update()
{
    DWORD inserted = 0;
    DWORD removed = 0;
    if (!m_started)
    {
        inserted = XGetDevices(XDEVICE_TYPE_MEMORY_UNIT);
        m_started = true;
    }
    else
    {
        XGetDeviceChanges(XDEVICE_TYPE_MEMORY_UNIT, &inserted, &removed);
    }
    for (int i = 0; i < EXTERNAL_SLOTS; i++)
    {
        // One that was swapped is in both
        if (removed & slot_mask(i))
        {
            Close(i);
        }
        if (inserted & slot_mask(i))
        {
            Open(i);
        }
        else
        {
            UpdateSlot(i);
        }
    }
}

void ExternalDrives::UpdateSlot(int index)
{
    Slot &slot = m_slots[index];
    if (slot.starter.IsRunning())
    {
        if (slot.starter.IsDone())
        {
            ShowStarted(index);
        }
    }
    else if (HasUsbDriveLostMedium(slot.letter))
    {
        // There may be another card in the reader
        Unmount(index);
        slot.tries_left = USB_TRIES;
        Start(index);
    }
    else if (slot.tries_left > 0 && (LONG)(GetTickCount() - slot.next_try) >= 0)
    {
        Start(index);
    }
}

void ExternalDrives::Open(int index)
{
    char name[DEVICE_NAME_MAX];
    KernelString device = {0, sizeof(name), name};
    Close(index);
    if (MU_CreateDeviceObject(index / SLOTS_PER_PORT, index % SLOTS_PER_PORT, &device) < 0)
    {
        return;
    }
    m_slots[index].device.assign(device.Buffer, device.Length);
    m_slots[index].tries_left = USB_TRIES;
    Start(index);
}

void ExternalDrives::Start(int index)
{
    Slot &slot = m_slots[index];
    const PluggedDevice device = {slot.device, slot.drive.port, slot.drive.slot, (char)(FIRST_UNIT_LETTER + index)};
    slot.starter.Begin(device);
}

void ExternalDrives::ShowStarted(int index)
{
    Slot &slot = m_slots[index];
    const StartedDrive &started = slot.starter.Finish();
    slot.tries_left = started.may_start ? slot.tries_left - 1 : 0;
    slot.next_try = GetTickCount() + USB_RETRY_MS;
    if (started.letter != 0)
    {
        const std::string usb_name = started.label.empty() ? Translated("USB drive") : started.label;
        slot.drive.letter = started.letter;
        slot.drive.is_memory_unit = started.is_memory_unit;
        slot.drive.name = started.is_memory_unit ? Say("Memory unit %1", port_name(index)) : usb_name;
        slot.letter = started.letter;
    }
    m_version += (slot.tries_left == 0) ? 1 : 0;
}

void ExternalDrives::Close(int index)
{
    Slot &slot = m_slots[index];
    if (slot.starter.IsRunning())
    {
        // Without the device it's done at once
        ShowStarted(index);
    }
    slot.tries_left = 0;
    if (slot.device.empty())
    {
        return;
    }
    Unmount(index);
    MU_CloseDeviceObject(slot.drive.port, slot.drive.slot);
    slot.device.erase();
    m_version++;
}

void ExternalDrives::Unmount(int index)
{
    Slot &slot = m_slots[index];
    const char letter = slot.letter;
    if (letter == 0)
    {
        return;
    }
    slot.letter = 0;
    m_version++;
    if (slot.drive.is_memory_unit)
    {
        Drives::Dismount(slot.device);
        Drives::Unlink(letter);
    }
    else
    {
        UnmountUsbDrive(letter);
    }
}

bool ExternalDrives::IsUnreadable(int index) const
{
    return !m_slots[index].device.empty() && m_slots[index].letter == 0 && m_slots[index].tries_left == 0;
}

std::string ExternalDrives::UnreadableLetters() const
{
    std::string letters;
    for (int i = 0; i < EXTERNAL_SLOTS; i++)
    {
        if (IsUnreadable(i))
        {
            letters += (char)(FIRST_UNIT_LETTER + i);
        }
    }
    return letters;
}

int ExternalDrives::IndexOfAny(char letter) const
{
    const int slot = letter - FIRST_UNIT_LETTER;
    return (slot >= 0 && slot < EXTERNAL_SLOTS && IsUnreadable(slot)) ? slot : IndexOf(letter);
}

std::string ExternalDrives::PortName(char letter) const
{
    return port_name(IndexOfAny(letter));
}

bool ExternalDrives::IsExternal(char letter) const
{
    return IndexOfAny(letter) >= 0;
}

bool ExternalDrives::Release(char letter, ReleasedDrive &released)
{
    const int index = IndexOfAny(letter);
    if (index < 0)
    {
        return false;
    }
    Unmount(index);
    released.device = m_slots[index].device;
    released.is_external = true;
    released.port = m_slots[index].drive.port;
    released.slot = m_slots[index].drive.slot;
    return true;
}

void ExternalDrives::Reopen(const ReleasedDrive &released)
{
    const int index = released.port * SLOTS_PER_PORT + released.slot;
    // Unless it was pulled out meanwhile
    if (!m_slots[index].device.empty())
    {
        Open(index);
    }
    if (m_slots[index].starter.IsRunning())
    {
        ShowStarted(index);
    }
}

int ExternalDrives::IndexOf(char letter) const
{
    const char upper = (letter >= 'a' && letter <= 'z') ? (char)(letter - 'a' + 'A') : letter;
    for (int i = 0; i < EXTERNAL_SLOTS; i++)
    {
        if (upper != 0 && m_slots[i].letter == upper)
        {
            return i;
        }
    }
    return -1;
}

bool ExternalDrives::IsMounted(char letter) const
{
    return IndexOf(letter) >= 0;
}

const ExternalDrive *ExternalDrives::Find(char letter) const
{
    const int index = IndexOf(letter);
    return (index < 0) ? NULL : &m_slots[index].drive;
}

std::vector<ExternalDrive> ExternalDrives::Mounted() const
{
    std::vector<ExternalDrive> drives;
    for (int i = 0; i < EXTERNAL_SLOTS; i++)
    {
        if (m_slots[i].letter != 0)
        {
            drives.push_back(m_slots[i].drive);
        }
    }
    return drives;
}

std::string ExternalDrives::Dismount(char letter) const
{
    const int index = IndexOf(letter);
    if (index < 0 || !m_slots[index].drive.is_memory_unit)
    {
        return "";
    }
    Drives::Dismount(m_slots[index].device);
    return m_slots[index].device;
}
