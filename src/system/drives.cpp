#include "drives.h"
#include "data_disc.h"
#include "kernel.h"
#include "path_utils.h"
#include "raw_device.h"
#include "text_utils.h"
#include "translation.h"
#include <string.h>

const char HOME_FOLDER[] = "B:\\";
static const char HOME_LETTER = 'B';
static const char FOLDER_FOR_DISCS[] = "E:\\ZeesDash";

struct DriveDevice
{
    char letter;
    const char *device;
};

static const DriveDevice g_DriveDevices[DRIVE_DEVICE_COUNT] = {
    {'C', "\\Device\\Harddisk0\\Partition2"},
    {'E', "\\Device\\Harddisk0\\Partition1"},
    {'F', "\\Device\\Harddisk0\\Partition6"},
    {'G', "\\Device\\Harddisk0\\Partition7"},
    {'X', "\\Device\\Harddisk0\\Partition3"},
    {'Y', "\\Device\\Harddisk0\\Partition4"},
    {'Z', "\\Device\\Harddisk0\\Partition5"},
    {'D', "\\Device\\Cdrom0"},
    // The second disk's, hdd1-C and so on. Only a BIOS that knows it has them.
    {'1', "\\Device\\Harddisk1\\Partition2"},
    {'2', "\\Device\\Harddisk1\\Partition1"},
    {'3', "\\Device\\Harddisk1\\Partition6"},
    {'4', "\\Device\\Harddisk1\\Partition7"},
    {'5', "\\Device\\Harddisk1\\Partition3"},
    {'6', "\\Device\\Harddisk1\\Partition4"},
    {'7', "\\Device\\Harddisk1\\Partition5"},
};

static char upper_letter(char letter)
{
    return (letter >= 'a' && letter <= 'z') ? (char)(letter - 'a' + 'A') : letter;
}

// -1 if no drive of the console has that letter
static int device_index(char letter)
{
    for (int i = 0; i < DRIVE_DEVICE_COUNT; i++)
    {
        if (g_DriveDevices[i].letter == upper_letter(letter))
        {
            return i;
        }
    }
    return -1;
}

static std::string drive_device(char letter)
{
    const int index = device_index(letter);
    return (index < 0) ? "" : g_DriveDevices[index].device;
}

void Drives::Dismount(const std::string &device)
{
    KernelString name = MakeKernelString(device);
    IoDismountVolumeByName(&name);
}

static std::string home_device()
{
    const std::string image(XeImageFileName.Buffer, XeImageFileName.Length);
    return image.substr(0, image.rfind('\\'));
}

static bool is_on_dvd(const std::string &device)
{
    return IsSameOrInside(device, drive_device('D'));
}

std::string LastingFolder()
{
    return is_on_dvd(home_device()) ? FOLDER_FOR_DISCS : HOME_FOLDER;
}

Drives::Drives() : m_home_device(home_device())
{
    for (int i = 0; i < DRIVE_DEVICE_COUNT; i++)
    {
        m_states[i] = DRIVE_MISSING;
    }
}

std::string Drives::HomeProgram()
{
    return FileNameOf(std::string(XeImageFileName.Buffer, XeImageFileName.Length));
}

char Drives::LetterOf(const std::string &device)
{
    for (int i = 0; i < DRIVE_DEVICE_COUNT; i++)
    {
        if (device == g_DriveDevices[i].device)
        {
            return g_DriveDevices[i].letter;
        }
    }
    return 0;
}

bool Drives::Link(char letter, const std::string &device)
{
    const std::string link = std::string("\\??\\") + upper_letter(letter) + ":";
    KernelString link_string = MakeKernelString(link);
    KernelString device_string = MakeKernelString(device);
    IoDeleteSymbolicLink(&link_string);
    return IoCreateSymbolicLink(&link_string, &device_string) >= 0;
}

void Drives::Unlink(char letter)
{
    const std::string link = std::string("\\??\\") + upper_letter(letter) + ":";
    KernelString link_string = MakeKernelString(link);
    IoDeleteSymbolicLink(&link_string);
}

Drives::DriveState Drives::Mount(int index) const
{
    const char letter = g_DriveDevices[index].letter;
    if (!Link(letter, g_DriveDevices[index].device))
    {
        return DRIVE_MISSING;
    }
    // The DVD drive is always there, a disc can come later
    if (letter == 'D' || Space(letter).total > 0)
    {
        return DRIVE_MOUNTED;
    }
    RawDevice partition;
    return (partition.Open(g_DriveDevices[index].device) && partition.Size() > 0) ? DRIVE_UNFORMATTED : DRIVE_MISSING;
}

void Drives::MountAll(bool drive_f, bool drive_g)
{
    Link(HOME_LETTER, m_home_device);
    for (int i = 0; i < DRIVE_DEVICE_COUNT; i++)
    {
        const char letter = g_DriveDevices[i].letter;
        const bool is_off = (letter == 'F' && !drive_f) || (letter == 'G' && !drive_g);
        m_states[i] = is_off ? DRIVE_MISSING : Mount(i);
    }
    // The second disk is where the DVD drive was
    if (HasSecondDisk() && !RunsFromDvd())
    {
        m_states[device_index('D')] = DRIVE_MISSING;
    }
}

void Drives::RemountDvd()
{
    // The dashboard's own disc: nothing it has open may be cut off
    if (RunsFromDvd())
    {
        return;
    }
    const std::string device = drive_device('D');
    Dismount(device);
    Link('D', device);
    ForgetDataDisc();
}

void Drives::RestoreDvdLetter() const
{
    Link('D', drive_device('D'));
}

bool Drives::IsMounted(char letter) const
{
    const int index = device_index(letter);
    return upper_letter(letter) == HOME_LETTER || (index >= 0 && m_states[index] == DRIVE_MOUNTED) || m_external.IsMounted(letter);
}

std::string Drives::MountedLetters() const
{
    std::string letters;
    for (char letter = 'A'; letter <= 'Z'; letter++)
    {
        if (letter != HOME_LETTER && IsMounted(letter))
        {
            letters += letter;
        }
    }
    for (int i = 0; i < DRIVE_DEVICE_COUNT; i++)
    {
        const char letter = g_DriveDevices[i].letter;
        if (IsSecondDiskLetter(letter) && IsMounted(letter))
        {
            letters += letter;
        }
    }
    return letters;
}

std::string Drives::Describe(char letter) const
{
    const ExternalDrive *drive = m_external.Find(letter);
    if (drive != NULL)
    {
        return drive->name;
    }
    if (IsMounted(letter))
    {
        return "";
    }
    return m_external.IsExternal(letter) ? Say("Port %1, not formatted", m_external.PortName(letter)) : Translated("Not formatted");
}

std::string Drives::UnformattedLetters() const
{
    std::string letters;
    for (int i = 0; i < DRIVE_DEVICE_COUNT; i++)
    {
        if (m_states[i] == DRIVE_UNFORMATTED)
        {
            letters += g_DriveDevices[i].letter;
        }
    }
    return letters + m_external.UnreadableLetters();
}

bool Drives::CanFormat(char letter) const
{
    const char upper = upper_letter(letter);
    const int index = device_index(letter);
    if (index < 0)
    {
        return upper != HOME_LETTER;
    }
    return upper != 'C' && upper != 'D' && m_states[index] != DRIVE_MISSING && !IsSameOrInside(m_home_device, g_DriveDevices[index].device);
}

bool Drives::Release(char letter, ReleasedDrive &released)
{
    const int index = device_index(letter);
    if (index < 0)
    {
        return m_external.Release(letter, released);
    }
    m_states[index] = DRIVE_UNFORMATTED;
    released.device = g_DriveDevices[index].device;
    released.is_external = false;
    Dismount(released.device);
    return true;
}

void Drives::Remount(const ReleasedDrive &released)
{
    // The kernel may have looked at it before it was ready
    Dismount(released.device);
    if (released.is_external)
    {
        m_external.Reopen(released);
        return;
    }
    for (int i = 0; i < DRIVE_DEVICE_COUNT; i++)
    {
        if (released.device == g_DriveDevices[i].device)
        {
            m_states[i] = Mount(i);
        }
    }
}

DriveSpace Drives::Space(char letter) const
{
    const DriveRoom room = ReadDriveRoom(std::string(1, letter) + ":\\");
    const DriveSpace space = {upper_letter(letter), room.total, room.free};
    return space;
}

bool Drives::HasSecondDisk() const
{
    for (int i = 0; i < DRIVE_DEVICE_COUNT; i++)
    {
        if (IsSecondDiskLetter(g_DriveDevices[i].letter) && IsMounted(g_DriveDevices[i].letter))
        {
            return true;
        }
    }
    return false;
}

// X:, Y: and Z:, where games keep temporary files
static bool is_cache_drive(char letter)
{
    const std::string name = DriveName(letter);
    return strchr("XYZ", name[name.size() - 1]) != NULL;
}

std::vector<DriveSpace> Drives::HardDiskSpace() const
{
    const bool two_disks = HasSecondDisk();
    std::vector<DriveSpace> drives;
    for (int i = 0; i < DRIVE_DEVICE_COUNT; i++)
    {
        const char letter = g_DriveDevices[i].letter;
        if (letter != 'D' && IsMounted(letter) && !(two_disks && is_cache_drive(letter)))
        {
            drives.push_back(Space(g_DriveDevices[i].letter));
        }
    }
    return drives;
}

std::string Drives::DevicePath(const std::string &path) const
{
    if (!IsAbsolutePath(path) || !IsMounted(path[0]) || m_external.IsMounted(path[0]))
    {
        return "";
    }
    const std::string device = (upper_letter(path[0]) == HOME_LETTER) ? m_home_device : drive_device(path[0]);
    return IsDriveRoot(path) ? device : device + path.substr(2);
}

std::string Drives::DisplayPath(const std::string &path) const
{
    if (!IsAbsolutePath(path) || upper_letter(path[0]) != HOME_LETTER)
    {
        return path;
    }
    for (int i = 0; i < DRIVE_DEVICE_COUNT; i++)
    {
        const std::string device = g_DriveDevices[i].device;
        if (IsSameOrInside(m_home_device, device))
        {
            const std::string folder = NormalizePath(std::string(1, g_DriveDevices[i].letter) + ":\\" + m_home_device.substr(device.size()));
            return IsDriveRoot(path) ? folder : JoinPath(folder, path.substr(3));
        }
    }
    return path;
}

bool Drives::RunsFromDvd() const
{
    return is_on_dvd(m_home_device);
}
