#include "ogg_song_source.h"
#include "opus.h"
#include "stb_vorbis_config.h"

static short to_sample(float value)
{
    const float scaled = value * 32768.0f;
    return (short)((scaled > 32767.0f) ? 32767.0f : (scaled < -32768.0f) ? -32768.0f : scaled);
}

// Vorbis, with stb_vorbis. It takes the file's bytes in order, as many at once
// as it needs.
class VorbisDecoder : public OggDecoder
{
  public:
    explicit VorbisDecoder(SongFile &file) : m_file(file), m_position(0), m_decoder(NULL)
    {
        memset(&m_about, 0, sizeof(m_about));
    }
    ~VorbisDecoder()
    {
        if (m_decoder != NULL)
        {
            stb_vorbis_close(m_decoder);
        }
    }
    bool Open();
    unsigned int Channels() const
    {
        return m_about.channels;
    }
    unsigned int SamplesPerSecond() const
    {
        return m_about.sample_rate;
    }
    unsigned int SkippedSamples() const
    {
        return 0;
    }
    bool Decode(std::vector<short> &samples);
    void GoTo(const OggPlace &place)
    {
        // It skips the first page it finds
        stb_vorbis_flush_pushdata(m_decoder);
        m_data.clear();
        m_position = place.page;
    }

  private:
    // At least twice as many. False at the file's end.
    bool ReadMore();
    void Forget(size_t size);

    SongFile &m_file;
    unsigned long long m_position; // In the file, of what is read next
    std::vector<unsigned char> m_data;
    stb_vorbis *m_decoder;
    stb_vorbis_info m_about;
};

static const size_t VORBIS_SMALLEST_READ = 16 * 1024;
static const size_t VORBIS_LARGEST_READ = 4 * 1024 * 1024; // The headers can have pictures

bool VorbisDecoder::ReadMore()
{
    const size_t old_size = m_data.size();
    const size_t wanted = max(old_size, VORBIS_SMALLEST_READ);
    if (old_size + wanted > VORBIS_LARGEST_READ || !m_file.Seek(m_position))
    {
        return false;
    }
    m_data.resize(old_size + wanted);
    const size_t read = m_file.Read(&m_data[old_size], wanted);
    m_data.resize(old_size + read);
    m_position += read;
    return read > 0;
}

void VorbisDecoder::Forget(size_t size)
{
    m_data.erase(m_data.begin(), m_data.begin() + size);
}

bool VorbisDecoder::Open()
{
    int error = VORBIS_need_more_data;
    int used = 0;
    while (m_decoder == NULL && error == VORBIS_need_more_data && ReadMore())
    {
        m_decoder = stb_vorbis_open_pushdata(&m_data[0], (int)m_data.size(), &used, &error, NULL);
    }
    if (m_decoder == NULL)
    {
        return false;
    }
    // Without the memory the pictures needed
    std::vector<unsigned char>(m_data.begin() + used, m_data.end()).swap(m_data);
    m_about = stb_vorbis_get_info(m_decoder);
    return true;
}

bool VorbisDecoder::Decode(std::vector<short> &samples)
{
    float **channels = NULL;
    int count = 0;
    int used = 0;
    while (used == 0)
    {
        if (!m_data.empty())
        {
            used = stb_vorbis_decode_frame_pushdata(m_decoder, &m_data[0], (int)m_data.size(), NULL, &channels, &count);
        }
        if (used == 0 && !ReadMore())
        {
            return false;
        }
    }
    Forget(used);
    const size_t old_size = samples.size();
    samples.resize(old_size + count * m_about.channels);
    for (int channel = 0; channel < m_about.channels; channel++)
    {
        for (int i = 0; i < count; i++)
        {
            samples[old_size + i * m_about.channels + channel] = to_sample(channels[channel][i]);
        }
    }
    return true;
}

// Opus, with libopus

static const int OPUS_SAMPLES_PER_SECOND = 48000; // Whatever was packed
static const int OPUS_LONGEST_PACKET = 5760;

class OpusSongDecoder : public OggDecoder
{
  public:
    // reader is after the headers
    OpusSongDecoder(OggReader &reader, const OpusHeader &header) : m_reader(reader), m_header(header), m_decoder(NULL)
    {
    }
    ~OpusSongDecoder()
    {
        opus_decoder_destroy(m_decoder);
    }
    bool Open();
    unsigned int Channels() const
    {
        return m_header.channels;
    }
    unsigned int SamplesPerSecond() const
    {
        return OPUS_SAMPLES_PER_SECOND;
    }
    unsigned int SkippedSamples() const
    {
        return m_header.skipped_samples;
    }
    bool Decode(std::vector<short> &samples);
    void GoTo(const OggPlace &place)
    {
        m_reader.GoTo(place.next_page);
        opus_decoder_ctl(m_decoder, OPUS_RESET_STATE);
    }

  private:
    OggReader &m_reader;
    const OpusHeader m_header;
    ::OpusDecoder *m_decoder;
    std::string m_packet;
};

bool OpusSongDecoder::Open()
{
    int error = OPUS_OK;
    if (m_header.channels == 0 || m_header.channels > MAX_SONG_CHANNELS)
    {
        return false;
    }
    m_decoder = opus_decoder_create(OPUS_SAMPLES_PER_SECOND, m_header.channels, &error);
    return m_decoder != NULL && opus_decoder_ctl(m_decoder, OPUS_SET_GAIN(m_header.gain)) == OPUS_OK;
}

bool OpusSongDecoder::Decode(std::vector<short> &samples)
{
    if (!m_reader.NextPacket(m_packet))
    {
        return false;
    }
    const size_t old_size = samples.size();
    samples.resize(old_size + OPUS_LONGEST_PACKET * m_header.channels);
    const int count = opus_decode(m_decoder, (const unsigned char *)m_packet.c_str(), (opus_int32)m_packet.size(), &samples[old_size], OPUS_LONGEST_PACKET, 0);
    // A damaged one is left out
    samples.resize(old_size + ((count > 0) ? count * m_header.channels : 0));
    return true;
}

// Both

OggSongSource::OggSongSource(const std::string &path)
    : FileSongSource(path), m_reader(m_song.file), m_decoder(NULL), m_used(0), m_to_skip(0), m_left(0), m_is_length_known(false)
{
}

OggSongSource::~OggSongSource()
{
    delete m_decoder;
}

bool OggSongSource::OpenDecoder(const std::string &header)
{
    if (IsVorbisHeader(header))
    {
        m_decoder = new VorbisDecoder(m_song.file);
    }
    else
    {
        m_decoder = new OpusSongDecoder(m_reader, ReadOpusHeader(header));
    }
    return m_decoder->Open() && SetFormat(m_decoder->Channels(), m_decoder->SamplesPerSecond());
}

bool OggSongSource::Open()
{
    std::string header;
    std::string tags;
    if (!m_song.file.Open(Path()) || !m_reader.NextPacket(header) || !m_reader.NextPacket(tags) || !OpenDecoder(header))
    {
        return false;
    }
    ReadOggTags(tags, m_song.tags);
    const unsigned int skipped = m_decoder->SkippedSamples();
    const unsigned long long end = m_reader.EndPosition();
    m_to_skip = skipped * m_decoder->Channels();
    m_is_length_known = end > skipped;
    if (m_is_length_known)
    {
        SetLength(end - skipped);
        m_left = (end - skipped) * m_decoder->Channels();
    }
    return true;
}

bool OggSongSource::DecodeMore()
{
    m_samples.clear();
    m_used = 0;
    if (!m_decoder->Decode(m_samples))
    {
        return false;
    }
    m_used = min(m_to_skip, m_samples.size());
    m_to_skip -= m_used;
    return true;
}

bool OggSongSource::Read(BYTE *data, DWORD size, DWORD &read)
{
    read = 0;
    while (read < size && (!m_is_length_known || m_left > 0) && (m_used < m_samples.size() || DecodeMore()))
    {
        size_t count = min((size - read) / sizeof(short), m_samples.size() - m_used);
        count = (m_is_length_known && m_left < count) ? (size_t)m_left : count;
        if (count > 0)
        {
            memcpy(data + read, &m_samples[m_used], count * sizeof(short));
        }
        m_used += count;
        m_left -= m_is_length_known ? count : 0;
        read += (DWORD)(count * sizeof(short));
    }
    return !m_song.file.HasFailed();
}

bool OggSongSource::Seek(unsigned int milliseconds)
{
    const unsigned int channels = m_decoder->Channels();
    const unsigned long long samples = SamplesIn(milliseconds);
    const unsigned long long total = SamplesIn(Milliseconds());
    if (!m_is_length_known || samples > total)
    {
        return false;
    }
    const OggPlace place = m_reader.FindPlace(samples + m_decoder->SkippedSamples());
    if (place.next_page == 0)
    {
        return false;
    }
    m_decoder->GoTo(place);
    m_samples.clear();
    m_used = 0;
    m_to_skip = (size_t)(samples + m_decoder->SkippedSamples() - place.position) * channels;
    m_left = (total - samples) * channels;
    return true;
}
