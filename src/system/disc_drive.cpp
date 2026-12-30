#include "disc_drive.h"
#include "data_disc.h"
#include "disc_volume.h"
#include "files.h"

static const char DISC_DEVICE[] = "\\Device\\Cdrom0";

static const DWORD CONTROL_READ_TOC = 0x24000;
static const DWORD CONTROL_RAW_READ = 0x2403E;
static const DWORD RAW_READ_SOUND = 2;
static const size_t TOC_MAX_SIZE = 804; // 99 tracks and the end

// What CONTROL_RAW_READ takes. The offset counts 2048 bytes a sector.
struct RawReadRequest
{
    LONGLONG offset;
    DWORD sector_count;
    DWORD mode;
};

bool DiscDrive::Open()
{
    return m_device.OpenReadOnly(DISC_DEVICE);
}

bool DiscDrive::ReadSectors(unsigned int first, unsigned int count, void *data)
{
    return m_device.Read((unsigned long long)first * DISC_SECTOR_SIZE, data, count * DISC_SECTOR_SIZE);
}

unsigned int DiscDrive::SectorCount()
{
    return (unsigned int)m_device.DiscSectors();
}

bool DiscDrive::ReadSound(unsigned int first, unsigned int count, void *data)
{
    RawReadRequest request = {(LONGLONG)first * DISC_SECTOR_SIZE, count, RAW_READ_SOUND};
    return m_device.Control(CONTROL_RAW_READ, &request, sizeof(request), data, count * CD_SECTOR_SIZE);
}

std::vector<CdTrack> DiscDrive::ReadTracks()
{
    unsigned char toc[TOC_MAX_SIZE];
    memset(toc, 0, sizeof(toc));
    return m_device.Control(CONTROL_READ_TOC, NULL, 0, toc, sizeof(toc)) ? ParseCdTracks(toc, sizeof(toc)) : std::vector<CdTrack>();
}

static DiscKind identify_disc()
{
    // One written with a PC can't start: the kernel doesn't read it
    if (FileExists("D:\\default.xbe") && !IsOnDataDisc("D:\\"))
    {
        return DISC_GAME;
    }
    if (FileExists("D:\\VIDEO_TS\\VIDEO_TS.IFO"))
    {
        return DISC_VIDEO;
    }
    std::vector<FileEntry> entries;
    if (ListFolder("D:\\", entries))
    {
        return DISC_DATA;
    }
    DiscDrive drive;
    return (drive.Open() && !drive.ReadTracks().empty()) ? DISC_AUDIO : DISC_UNKNOWN;
}

void DiscCheck::Run()
{
    m_kind = identify_disc();
}
