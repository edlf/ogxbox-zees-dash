#ifndef DISC_DRIVE_H_
#define DISC_DRIVE_H_

#include "cd_tracks.h"
#include "disc_settings.h"
#include "progress_task.h"
#include "raw_device.h"
#include <vector>

// The DVD drive's disc, sector by sector
class DiscDrive
{
  public:
    bool Open();
    // Whole sectors of a data disc
    bool ReadSectors(unsigned int first, unsigned int count, void *data);
    // Of a data disc, 0 if it isn't known
    unsigned int SectorCount();
    // CD_SECTOR_SIZE bytes each: 44100 Hz, 16 bits, two channels
    bool ReadSound(unsigned int first, unsigned int count, void *data);
    // Empty if it isn't an audio CD
    std::vector<CdTrack> ReadTracks();

  private:
    RawDevice m_device;
};

// Finds out what the disc is, which can take the drive some seconds
class DiscCheck : public ProgressTask
{
  public:
    DiscCheck() : m_kind(DISC_UNKNOWN)
    {
    }
    void Run();
    DiscKind Kind() const
    {
        return m_kind;
    }

  private:
    DiscKind m_kind;
};

#endif // DISC_DRIVE_H_
