#include "info_pages.h"
#include "languages.h"
#include "console_identity.h"
#include "console_labels.h"
#include "console_name.h"
#include "console_network.h"
#include "console_video.h"
#include "kernel.h"
#include "path_utils.h"
#include "smc.h"
#include "stored_settings.h"
#include "temperature.h"
#include "text_utils.h"
#include "version.h"
#include "translation.h"

static const char NOT_REPORTED[] = "not reported";
static const unsigned int SECTOR_SIZE = 512;

static void add(InfoPage &page, const std::string &label, const std::string &value, Color color = COLOR_WHITE)
{
    const InfoLine line = {Translated(label), Translated(value.empty() ? NOT_REPORTED : value), color};
    page.lines.push_back(line);
}

InfoPages::InfoPages(const InfoSources &sources)
    : m_ui(sources.ui), m_input(sources.input), m_drives(sources.drives), m_network(sources.network), m_has_second_disk(false), m_shows_fahrenheit(false)
{
}

void InfoPages::Prepare()
{
    IdeDevice second_disk;
    m_has_second_disk = second_disk.OpenHardDisk(1);
    m_kinds.clear();
    m_kinds.push_back(PAGE_DASHBOARD);
    m_kinds.push_back(PAGE_CONSOLE);
    m_kinds.push_back(PAGE_FIRST_DISK);
    if (m_has_second_disk)
    {
        m_kinds.push_back(PAGE_SECOND_DISK);
    }
    m_kinds.push_back(PAGE_DRIVES);
    m_kinds.push_back(PAGE_NETWORK);
}

InfoPage InfoPages::Read(int index) const
{
    switch (m_kinds[index])
    {
    case PAGE_CONSOLE:
        return ReadConsole();
    case PAGE_FIRST_DISK:
        return ReadHardDisk(0);
    case PAGE_SECOND_DISK:
        return ReadHardDisk(1);
    case PAGE_DRIVES:
        return ReadDrives();
    case PAGE_NETWORK:
        return ReadNetwork();
    default:
        return ReadDashboard();
    }
}

static std::string describe_temperature(int celsius, bool in_fahrenheit)
{
    return (celsius > 0) ? DescribeTemperature(celsius, in_fahrenheit) : NOT_REPORTED;
}

static std::string describe_av_cable()
{
    switch (XGetAVPack())
    {
    case XC_AV_PACK_SCART:
        return "SCART";
    case XC_AV_PACK_HDTV:
        return Translated("component (HDTV)");
    case XC_AV_PACK_VGA:
        return "VGA";
    case XC_AV_PACK_RFU:
        return Translated("antenna (RF)");
    case XC_AV_PACK_SVIDEO:
        return "S-Video";
    case XC_AV_PACK_STANDARD:
        return Translated("composite");
    default:
        return NOT_REPORTED;
    }
}

// "1, 3"
static std::string describe_ports(DWORD ports)
{
    std::string text;
    for (int port = 0; port < XGetPortCount(); port++)
    {
        if (ports & (1 << port))
        {
            text += FormatText(text.empty() ? Translated("port %d") : ", %d", port + 1);
        }
    }
    return text.empty() ? Translated("none") : text;
}

InfoPage InfoPages::ReadDashboard() const
{
    MEMORYSTATUS memory;
    GlobalMemoryStatus(&memory);
    InfoPage page = {"Dashboard and temperatures"};
    add(page, "Dashboard", PROGRAM_NAME " " PROGRAM_VERSION);
    add(page, "Runs from", m_drives.DisplayPath(JoinPath(HOME_FOLDER, Drives::HomeProgram())));
    add(page, "Memory", FormatText(Translated("%s, %s free"), FormatSize(memory.dwTotalPhys).c_str(), FormatSize(memory.dwAvailPhys).c_str()));
    add(page, "Video mode", FormatText("%ls", m_ui.GetVideoModeName()));
    add(page, "AV cable", describe_av_cable());
    add(page, "CPU", describe_temperature(ReadCpuTemperature(), m_shows_fahrenheit));
    add(page, "Motherboard", describe_temperature(ReadBoardTemperature(), m_shows_fahrenheit));
    add(page, "Fan", FormatText("%d%%", ReadFanPercent()));
    add(page, "Controllers", describe_ports(m_input.PadPorts()));
    add(page, "USB keyboard", describe_ports(m_input.KeyboardPorts()));
    return page;
}

static std::string describe_language()
{
    const std::string language = ConsoleLanguageName();
    return language.empty() ? "not set" : language;
}

static std::string describe_sound()
{
    const DWORD flags = XGetAudioFlags();
    std::string text = DescribeSpeakers(flags);
    text += (flags & XC_AUDIO_FLAGS_ENABLE_AC3) ? Translated(", Dolby Digital") : "";
    text += (flags & XC_AUDIO_FLAGS_ENABLE_DTS) ? Translated(", DTS") : "";
    return text;
}

InfoPage InfoPages::ReadConsole() const
{
    const VideoChip video_chip = ReadVideoChip();
    const std::string smc_version = ReadSmcVersion();
    const std::string serial = ReadSerialNumber();
    const std::string made = DescribeManufacture(serial);
    InfoPage page = {"Console"};
    add(page, "Name", ReadConsoleName());
    add(page, "Version", DescribeConsoleVersion(smc_version, video_chip));
    add(page, "Serial number", serial);
    add(page, "Made in", made.empty() ? Translated("unknown") : made);
    add(page, "HDD key", ReadHardDiskKey());
    add(page, "MAC address", Network::MacAddress());
    add(page, "Kernel", FormatText("%d.%d.%d.%d", XboxKrnlVersion.Major, XboxKrnlVersion.Minor, XboxKrnlVersion.Build, XboxKrnlVersion.Qfe & 0x7FFF));
    add(page, "Video chip", DescribeVideoChip(video_chip));
    add(page, "Chip revisions", FormatText("SMC %s, GPU %02X, MCPX %02X", smc_version.c_str(), XboxHardwareInfo.GpuRevision, XboxHardwareInfo.McpRevision));
    add(page, "Game region", DescribeGameRegion(XGetGameRegion()));
    add(page, "TV standard", DescribeVideoStandard(ReadConsoleVideo().standard));
    add(page, "DVD region", DescribeDvdRegion(ReadStoredNumber(STORED_DVD_REGION)));
    add(page, "Language", describe_language());
    add(page, "Sound", describe_sound());
    add(page, "Parental control", DescribeGameRating(XGetParentalControlSetting()));
    return page;
}

static void add_size(InfoPage &page, const DriveIdentity &identity, unsigned long long bios_sectors)
{
    const std::string size = FormatSize(identity.sectors * SECTOR_SIZE);
    if (bios_sectors != 0 && bios_sectors < identity.sectors)
    {
        add(page, "Size", Say("%1, but the BIOS only uses %2", size, FormatSize(bios_sectors * SECTOR_SIZE)), COLOR_YELLOW);
        return;
    }
    add(page, "Size", size);
}

static std::string describe_disk_type(const DriveIdentity &identity)
{
    static const unsigned int SLOWEST_RATE = 0x0401; // Smaller ones mean something else
    static const unsigned int NO_RATE = 0xFFFF;
    const std::string sectors =
        (identity.physical_sector_bytes > SECTOR_SIZE) ? FormatText(Translated(", %u byte sectors"), identity.physical_sector_bytes) : "";
    if (identity.rotation_rate == 1)
    {
        return "SSD" + sectors;
    }
    const bool has_rate = identity.rotation_rate >= SLOWEST_RATE && identity.rotation_rate < NO_RATE;
    return (has_rate ? FormatText(Translated("hard disk, %u rpm"), identity.rotation_rate) : Translated(NOT_REPORTED)) + sectors;
}

static std::string describe_speed(const DriveIdentity &identity)
{
    if (identity.ultra_dma < 0)
    {
        return NOT_REPORTED;
    }
    const std::string best = FormatText(Translated(", the disk can do %d"), identity.fastest_ultra_dma);
    return FormatText(Translated("Ultra DMA %d"), identity.ultra_dma) + (identity.fastest_ultra_dma > identity.ultra_dma ? best : "");
}

static std::string describe_lock(DiskLock lock)
{
    switch (lock)
    {
    case LOCK_ON:
        return Translated("locked");
    case LOCK_OFF:
        return Translated("not locked");
    default:
        return Translated("this disk can't be locked");
    }
}

static std::string describe_count(long long count)
{
    return (count < 0) ? NOT_REPORTED : FormatText("%I64d", count);
}

static void add_smart(InfoPage &page, IdeDevice &device, bool in_fahrenheit)
{
    const DiskHealth health = device.ReadHealth();
    const SmartValues values = device.ReadSmart();
    const Color health_color = (health == HEALTH_FAILING) ? COLOR_RED : COLOR_WHITE;
    add(page,
        "Health",
        (health == HEALTH_FAILING) ? Translated("failing: copy what matters")
        : (health == HEALTH_GOOD)  ? Translated("good")
                                   : NOT_REPORTED,
        health_color);
    add(page, "Temperature", describe_temperature(values.temperature, in_fahrenheit));
    add(page, "Hours on", describe_count(values.hours_on));
    add(page, "Times started", describe_count(values.times_started));
    add(page, "Bad, replaced", describe_count(values.replaced_sectors), values.replaced_sectors > 0 ? COLOR_YELLOW : COLOR_WHITE);
    add(page, "Unreadable", describe_count(values.unreadable_sectors), values.unreadable_sectors > 0 ? COLOR_RED : COLOR_WHITE);
}

InfoPage InfoPages::ReadHardDisk(int disk) const
{
    static const char *const cables[] = {NOT_REPORTED, "40 wires", "80 wires"};
    InfoPage page = {m_has_second_disk ? FormatText(Translated("Hard disk %d"), disk + 1) : Translated("Hard disk")};
    IdeDevice device;
    DriveIdentity identity;
    if (!device.OpenHardDisk(disk) || !device.ReadIdentity(identity))
    {
        add(page, "Model", "the disk doesn't answer", COLOR_YELLOW);
        return page;
    }
    add(page, "Model", identity.model);
    add(page, "Serial number", identity.serial);
    add(page, "Firmware", identity.firmware);
    add_size(page, identity, device.BiosSectors());
    add(page, "Type", describe_disk_type(identity));
    add(page, "Lock", describe_lock(identity.lock));
    add(page, "Speed", describe_speed(identity));
    add(page, "IDE cable", cables[identity.cable]);
    if (identity.has_smart)
    {
        add_smart(page, device, m_shows_fahrenheit);
    }
    else
    {
        add(page, "Health", "the disk doesn't check itself (SMART)");
    }
    return page;
}

static std::string describe_dvd_drive()
{
    IdeDevice device;
    DriveIdentity identity;
    if (!device.OpenDvdDrive())
    {
        return Translated("none");
    }
    return device.ReadIdentity(identity) ? identity.model + " " + identity.firmware : NOT_REPORTED;
}

static std::string describe_tray()
{
    switch (ReadTrayState())
    {
    case TRAY_OPEN:
        return Translated("open");
    case TRAY_EMPTY:
        return Translated("no disc");
    case TRAY_HAS_DISC:
        return Translated("has a disc");
    default:
        return Translated("busy");
    }
}

InfoPage InfoPages::ReadDrives() const
{
    static const char DVD_LETTER = 'D';
    InfoPage page = {"Drives"};
    const std::string letters = m_drives.MountedLetters();
    for (size_t i = 0; i < letters.size(); i++)
    {
        if (letters[i] != DVD_LETTER)
        {
            const DriveSpace space = m_drives.Space(letters[i]);
            const std::string name = m_drives.Describe(letters[i]);
            const std::string sizes = Say("%1 free of %2", FormatSize(space.free), FormatSize(space.total));
            add(page, DriveName(letters[i]) + ":", name.empty() ? sizes : sizes + ", " + name);
        }
    }
    const std::string unformatted = m_drives.UnformattedLetters();
    for (size_t i = 0; i < unformatted.size(); i++)
    {
        add(page, DriveName(unformatted[i]) + ":", m_drives.Describe(unformatted[i]), COLOR_YELLOW);
    }
    // A second disk has the DVD drive's place
    if (!m_has_second_disk)
    {
        add(page, "DVD drive", describe_dvd_drive());
        add(page, "DVD tray", describe_tray());
    }
    return page;
}

// The router's are only known once the console has saved them, with a mask
static std::string describe_ip(IpAddress address, const NetSettings &used)
{
    if (address != 0)
    {
        return FormatIpAddress(address);
    }
    return (used.mask == 0) ? Translated("not known yet") : Translated("none");
}

InfoPage InfoPages::ReadNetwork() const
{
    const NetSettings saved = LoadNetSettings();
    const NetSettings used = NetSettingsInUse(saved);
    InfoPage page = {"Network"};
    add(page, "IP address", m_network.DescribeAddress());
    add(page, "Given", saved.automatic_address ? Translated("automatically (DHCP)") : Translated("by hand"));
    add(page, "Subnet mask", describe_ip(used.mask, used));
    add(page, "Gateway", describe_ip(used.gateway, used));
    add(page, "First DNS", describe_ip(used.first_dns, used));
    add(page, "Second DNS", describe_ip(used.second_dns, used));
    add(page, "MAC address", Network::MacAddress());
    add(page, "Cable", Network::DescribeCable());
    add(page, "FTP server", m_network.DescribeFtp());
    return page;
}
