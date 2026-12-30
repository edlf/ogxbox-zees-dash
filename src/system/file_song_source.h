#ifndef FILE_SONG_SOURCE_H_
#define FILE_SONG_SOURCE_H_

// What the songs' decoders have in common

#include "archive_file.h"
#include "sound_source.h"
#include <string>

// A song's file, as the decoders read it: from wherever it was left
class SongFile : public ByteSource
{
  public:
    explicit SongFile(const volatile bool &is_stopping) : m_is_stopping(is_stopping), m_position(0), m_failed(false)
    {
    }
    bool Open(const std::string &path)
    {
        return m_file.Open(path, FileStream::READ);
    }
    // What there is, up to size. Nothing any more once it stops.
    size_t Read(void *data, size_t size)
    {
        DWORD read = 0;
        if (m_is_stopping)
        {
            return 0;
        }
        m_failed = !m_file.Read(data, (DWORD)size, read) || m_failed;
        m_position += read;
        return read;
    }
    // Not outside of the file
    bool Seek(long long position)
    {
        if (m_is_stopping || position < 0 || position > (long long)m_file.Size() || !m_file.Seek(position))
        {
            return false;
        }
        m_position = position;
        return true;
    }
    long long Position() const
    {
        return m_position;
    }
    unsigned long long Size() const
    {
        return m_file.Size();
    }
    bool Read(unsigned long long offset, void *data, size_t size)
    {
        return Seek(offset) && Read(data, size) == size;
    }
    // It couldn't be read, like when the drive was pulled out
    bool HasFailed() const
    {
        return m_failed;
    }

  private:
    SongFile(const SongFile &);
    SongFile &operator=(const SongFile &);

    const volatile bool &m_is_stopping;
    FileStream m_file;
    long long m_position;
    bool m_failed;
};

// The decoders get one pointer for both
struct SongInput
{
    explicit SongInput(const volatile bool &is_stopping) : file(is_stopping)
    {
    }

    SongFile file;
    SongTags tags;
};

static const unsigned int MAX_SONG_CHANNELS = 2;

class FileSongSource : public SoundSource
{
  public:
    explicit FileSongSource(const std::string &path)
        : m_milliseconds(0), m_song(IsStopping()), m_path(path), m_format(MakeSoundFormat(MAX_SONG_CHANNELS, 44100))
    {
    }
    const WAVEFORMATEX &Format() const
    {
        return m_format;
    }
    unsigned int Milliseconds() const
    {
        return m_milliseconds;
    }
    SongTags Tags() const
    {
        return m_song.tags;
    }

  protected:
    // False if the console can't play it
    bool SetFormat(unsigned int channels, unsigned int samples_per_second)
    {
        m_format = MakeSoundFormat(channels, samples_per_second);
        return channels > 0 && channels <= MAX_SONG_CHANNELS && samples_per_second > 0;
    }
    void SetLength(unsigned long long samples)
    {
        m_milliseconds = (unsigned int)(samples * 1000 / m_format.nSamplesPerSec);
    }
    unsigned long long SamplesIn(unsigned int milliseconds) const
    {
        return (unsigned long long)milliseconds * m_format.nSamplesPerSec / 1000;
    }
    const std::string &Path() const
    {
        return m_path;
    }

    unsigned int m_milliseconds;
    SongInput m_song;

  private:
    FileSongSource(const FileSongSource &);
    FileSongSource &operator=(const FileSongSource &);

    std::string m_path;
    WAVEFORMATEX m_format;
};

#endif // FILE_SONG_SOURCE_H_
