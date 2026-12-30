#ifndef OGG_SONG_SOURCE_H_
#define OGG_SONG_SOURCE_H_

#include "file_song_source.h"
#include "ogg_reader.h"
#include <vector>

// One of the ways the sound in an Ogg file is packed
class OggDecoder
{
  public:
    virtual ~OggDecoder()
    {
    }
    // False if it can't be played
    virtual bool Open() = 0;
    virtual unsigned int Channels() const = 0;
    virtual unsigned int SamplesPerSecond() const = 0;
    // The first ones aren't to be heard
    virtual unsigned int SkippedSamples() const = 0;
    // Adds some to samples, all channels. False at the end.
    virtual bool Decode(std::vector<short> &samples) = 0;
    // Goes on after place
    virtual void GoTo(const OggPlace &place) = 0;
};

// .ogg, .oga and .opus: Vorbis or Opus, whatever the name says
class OggSongSource : public FileSongSource
{
  public:
    explicit OggSongSource(const std::string &path);
    ~OggSongSource();
    bool Open();
    bool Read(BYTE *data, DWORD size, DWORD &read);
    bool Seek(unsigned int milliseconds);

  private:
    bool OpenDecoder(const std::string &header);
    // Leaves out those that aren't to be heard. False at the end.
    bool DecodeMore();

    OggReader m_reader;
    OggDecoder *m_decoder;
    std::vector<short> m_samples; // Decoded, from m_used on not played yet
    size_t m_used;
    size_t m_to_skip;               // Of all channels, like the next one
    unsigned long long m_left;      // Until the end the file says
    bool m_is_length_known;
};

#endif // OGG_SONG_SOURCE_H_
