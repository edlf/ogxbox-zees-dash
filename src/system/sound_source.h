#ifndef SOUND_SOURCE_H_
#define SOUND_SOURCE_H_

#include "cd_tracks.h"
#include "disc_drive.h"
#include "song_tags.h"
#include <xtl.h>
#include <dsound.h>
#include <vector>

// Where a song's sound waves come from. Used by the player's thread only.
class SoundSource
{
  public:
    SoundSource() : m_is_stopping(false)
    {
    }
    virtual ~SoundSource()
    {
    }
    virtual bool Open() = 0;
    // Once it's open
    virtual const WAVEFORMATEX &Format() const = 0;
    // read is 0 at the end
    virtual bool Read(BYTE *data, DWORD size, DWORD &read) = 0;
    // Reading goes on from about there. False if it can't, then it may go on elsewhere.
    virtual bool Seek(unsigned int milliseconds) = 0;
    // 0 if it isn't known
    virtual unsigned int Milliseconds() const = 0;
    virtual SongTags Tags() const = 0;

    // From another thread: what it's doing fails soon, and so does all after
    void Stop()
    {
        m_is_stopping = true;
    }

  protected:
    const volatile bool &IsStopping() const
    {
        return m_is_stopping;
    }

  private:
    volatile bool m_is_stopping;
};

// 16 bits a sample
WAVEFORMATEX MakeSoundFormat(unsigned int channels, unsigned int samples_per_second);

class CdTrackSource : public SoundSource
{
  public:
    explicit CdTrackSource(const CdTrack &track);
    bool Open();
    const WAVEFORMATEX &Format() const
    {
        return m_format;
    }
    bool Read(BYTE *data, DWORD size, DWORD &read);
    bool Seek(unsigned int milliseconds);
    unsigned int Milliseconds() const
    {
        return m_milliseconds;
    }
    SongTags Tags() const
    {
        return SongTags();
    }

  private:
    bool FillBuffer();

    DiscDrive m_drive;
    WAVEFORMATEX m_format;
    unsigned int m_milliseconds;
    const unsigned int m_first_sector;
    unsigned int m_next_sector;
    unsigned int m_end_sector;
    std::vector<BYTE> m_buffer; // Whole sectors
    size_t m_used;              // Of the buffer
    size_t m_filled;
};

#endif // SOUND_SOURCE_H_
