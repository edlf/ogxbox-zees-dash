#include "sound_source.h"

static const unsigned int CD_READ_SECTORS = 16;
static const int CD_READ_TRIES = 3; // Scratches

WAVEFORMATEX MakeSoundFormat(unsigned int channels, unsigned int samples_per_second)
{
    WAVEFORMATEX format;
    memset(&format, 0, sizeof(format));
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = (WORD)channels;
    format.nSamplesPerSec = samples_per_second;
    format.wBitsPerSample = 16;
    format.nBlockAlign = (WORD)(channels * sizeof(short));
    format.nAvgBytesPerSec = samples_per_second * format.nBlockAlign;
    return format;
}

CdTrackSource::CdTrackSource(const CdTrack &track)
    : m_format(MakeSoundFormat(2, 44100)), m_milliseconds(CdTrackMilliseconds(track)), m_first_sector(track.first_sector), m_next_sector(track.first_sector),
      m_end_sector(track.first_sector + track.sector_count), m_buffer(CD_READ_SECTORS * CD_SECTOR_SIZE), m_used(0), m_filled(0)
{
}

bool CdTrackSource::Open()
{
    return m_drive.Open();
}

bool CdTrackSource::FillBuffer()
{
    const unsigned int count = min(CD_READ_SECTORS, m_end_sector - m_next_sector);
    bool ok = false;
    for (int i = 0; i < CD_READ_TRIES && !ok && !IsStopping(); i++)
    {
        ok = m_drive.ReadSound(m_next_sector, count, &m_buffer[0]);
    }
    m_next_sector += count;
    m_used = 0;
    m_filled = count * CD_SECTOR_SIZE;
    return ok;
}

bool CdTrackSource::Seek(unsigned int milliseconds)
{
    const unsigned int sector = (unsigned int)((unsigned long long)milliseconds * CD_SECTORS_PER_SECOND / 1000);
    m_next_sector = min(m_first_sector + sector, m_end_sector);
    m_used = 0;
    m_filled = 0;
    return true;
}

bool CdTrackSource::Read(BYTE *data, DWORD size, DWORD &read)
{
    read = 0;
    while (read < size && (m_used < m_filled || m_next_sector < m_end_sector))
    {
        if (m_used == m_filled && !FillBuffer())
        {
            return false;
        }
        const DWORD part = min(size - read, (DWORD)(m_filled - m_used));
        memcpy(data + read, &m_buffer[m_used], part);
        read += part;
        m_used += part;
    }
    return true;
}
