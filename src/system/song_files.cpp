#include "song_files.h"
#include "dr_libs.h"
#include "file_song_source.h"
#include "ogg_song_source.h"
#include "path_utils.h"

const char SONG_EXTENSIONS[] = " mp3 flac ogg oga opus wma wav ";

bool IsSong(const std::string &path)
{
    const std::string extension = ExtensionOf(path);
    return !extension.empty() && std::string(SONG_EXTENSIONS).find(" " + extension + " ") != std::string::npos;
}

// What dr_libs calls, the same for its three decoders

static size_t read_song(void *song, void *data, size_t size)
{
    return ((SongInput *)song)->file.Read(data, size);
}

template <typename Origin> static unsigned int seek_song(void *song, int offset, Origin origin)
{
    enum
    {
        FROM_START,
        FROM_HERE,
        FROM_END
    };
    SongFile &file = ((SongInput *)song)->file;
    const long long start = ((int)origin == FROM_END) ? file.Size() : ((int)origin == FROM_HERE) ? file.Position() : 0;
    return file.Seek(start + offset) ? 1 : 0;
}

template <typename Position> static unsigned int tell_song(void *song, Position *position)
{
    *position = ((SongInput *)song)->file.Position();
    return 1;
}

// .mp3

class Mp3Source : public FileSongSource
{
  public:
    explicit Mp3Source(const std::string &path) : FileSongSource(path), m_is_open(false)
    {
    }
    ~Mp3Source()
    {
        if (m_is_open)
        {
            drmp3_uninit(&m_decoder);
        }
    }
    bool Open();
    bool Read(BYTE *data, DWORD size, DWORD &read)
    {
        const unsigned int block = Format().nBlockAlign;
        read = (DWORD)drmp3_read_pcm_frames_s16(&m_decoder, size / block, (drmp3_int16 *)data) * block;
        return !m_song.file.HasFailed();
    }
    bool Seek(unsigned int milliseconds);

  private:
    void ReadLength();

    drmp3 m_decoder;
    bool m_is_open;
};

// The tag at the file's end comes first, so the newer one at the start wins
static void read_mp3_tag(void *song, const drmp3_metadata *metadata)
{
    static const size_t LONGEST_READ = 1024 * 1024; // There can be large pictures after the texts
    SongTags &tags = ((SongInput *)song)->tags;
    const unsigned char *data = (const unsigned char *)metadata->pRawData;
    const size_t size = min(metadata->rawDataSize, LONGEST_READ);
    if (metadata->type == DRMP3_METADATA_TYPE_ID3V1)
    {
        ReadId3v1(data, size, tags);
    }
    else if (metadata->type == DRMP3_METADATA_TYPE_ID3V2)
    {
        ReadId3v2(data, size, tags);
    }
}

bool Mp3Source::Open()
{
    if (!m_song.file.Open(Path()))
    {
        return false;
    }
    m_is_open = drmp3_init(&m_decoder, read_song, seek_song, tell_song, read_mp3_tag, &m_song, NULL) != 0;
    if (!m_is_open || !SetFormat(m_decoder.channels, m_decoder.sampleRate))
    {
        return false;
    }
    ReadLength();
    return true;
}

// Without a count in the file it's worked out from the first frame's bitrate:
// counting would read all of it
void Mp3Source::ReadLength()
{
    const unsigned int bitrate = Mp3Bitrate(m_decoder.decoder.header);
    if (m_decoder.totalPCMFrameCount != DRMP3_UINT64_MAX)
    {
        SetLength(m_decoder.totalPCMFrameCount);
    }
    else if (bitrate > 0)
    {
        m_milliseconds = (unsigned int)((m_song.file.Size() - m_decoder.streamStartOffset) * 8 / bitrate);
    }
}

// To the part of the file the time is in: drmp3_seek_to_pcm_frame() would decode
// all that is before it
bool Mp3Source::Seek(unsigned int milliseconds)
{
    const unsigned long long size = m_song.file.Size() - m_decoder.streamStartOffset;
    if (m_milliseconds == 0 || milliseconds > m_milliseconds || !m_song.file.Seek(m_decoder.streamStartOffset + size * milliseconds / m_milliseconds))
    {
        return false;
    }
    m_decoder.streamCursor = m_song.file.Position();
    m_decoder.pcmFramesConsumedInMP3Frame = 0;
    m_decoder.pcmFramesRemainingInMP3Frame = 0;
    m_decoder.currentPCMFrame = m_decoder.delayInPCMFrames + SamplesIn(milliseconds);
    m_decoder.dataSize = 0;
    m_decoder.dataConsumed = 0;
    // The time is a guess, so it can't tell when the song ends
    m_decoder.totalPCMFrameCount = DRMP3_UINT64_MAX;
    m_decoder.atEnd = 0;
    drmp3dec_init(&m_decoder.decoder);
    return true;
}

// .flac

class FlacSource : public FileSongSource
{
  public:
    explicit FlacSource(const std::string &path) : FileSongSource(path), m_decoder(NULL)
    {
    }
    ~FlacSource()
    {
        drflac_close(m_decoder);
    }
    bool Open();
    bool Read(BYTE *data, DWORD size, DWORD &read)
    {
        const unsigned int block = Format().nBlockAlign;
        read = (DWORD)drflac_read_pcm_frames_s16(m_decoder, size / block, (drflac_int16 *)data) * block;
        return !m_song.file.HasFailed();
    }
    bool Seek(unsigned int milliseconds)
    {
        return drflac_seek_to_pcm_frame(m_decoder, SamplesIn(milliseconds)) != 0;
    }

  private:
    drflac *m_decoder;
};

static void read_flac_tags(void *song, drflac_metadata *metadata)
{
    if (metadata->type != DRFLAC_METADATA_BLOCK_TYPE_VORBIS_COMMENT)
    {
        return;
    }
    drflac_vorbis_comment_iterator next;
    drflac_init_vorbis_comment_iterator(&next, metadata->data.vorbis_comment.commentCount, metadata->data.vorbis_comment.pComments);
    drflac_uint32 length = 0;
    const char *tag = drflac_next_vorbis_comment(&next, &length);
    while (tag != NULL)
    {
        ReadVorbisComment(std::string(tag, length), ((SongInput *)song)->tags);
        tag = drflac_next_vorbis_comment(&next, &length);
    }
}

bool FlacSource::Open()
{
    if (!m_song.file.Open(Path()))
    {
        return false;
    }
    m_decoder = drflac_open_with_metadata(read_song, seek_song, tell_song, read_flac_tags, &m_song, NULL);
    if (m_decoder == NULL || !SetFormat(m_decoder->channels, m_decoder->sampleRate))
    {
        return false;
    }
    SetLength(m_decoder->totalPCMFrameCount);
    return true;
}

// .wav

class WavSource : public FileSongSource
{
  public:
    explicit WavSource(const std::string &path) : FileSongSource(path), m_is_open(false)
    {
    }
    ~WavSource()
    {
        if (m_is_open)
        {
            drwav_uninit(&m_decoder);
        }
    }
    bool Open()
    {
        m_is_open = m_song.file.Open(Path()) && drwav_init(&m_decoder, read_song, seek_song, tell_song, &m_song, NULL);
        if (!m_is_open || !SetFormat(m_decoder.channels, m_decoder.sampleRate))
        {
            return false;
        }
        SetLength(m_decoder.totalPCMFrameCount);
        return true;
    }
    bool Read(BYTE *data, DWORD size, DWORD &read)
    {
        const unsigned int block = Format().nBlockAlign;
        read = (DWORD)drwav_read_pcm_frames_s16(&m_decoder, size / block, (drwav_int16 *)data) * block;
        return !m_song.file.HasFailed();
    }
    bool Seek(unsigned int milliseconds)
    {
        return drwav_seek_to_pcm_frame(&m_decoder, SamplesIn(milliseconds)) != 0;
    }

  private:
    drwav m_decoder;
    bool m_is_open;
};

// .wma, with the XDK's decoder

class WmaSource : public FileSongSource
{
  public:
    explicit WmaSource(const std::string &path) : FileSongSource(path), m_decoder(NULL), m_is_past_end(false)
    {
    }
    ~WmaSource()
    {
        if (m_decoder != NULL)
        {
            m_decoder->Release();
        }
    }
    bool Open();
    bool Read(BYTE *data, DWORD size, DWORD &read);
    bool Seek(unsigned int milliseconds);

  private:
    // The decoder reads through this, so it works on drives the kernel doesn't know
    static DWORD CALLBACK GiveData(LPVOID source, DWORD offset, DWORD size, LPVOID *data);

    XWmaFileMediaObject *m_decoder;
    std::vector<BYTE> m_data; // What it was given last
    bool m_is_past_end;       // It wanted more than there is
};

DWORD CALLBACK WmaSource::GiveData(LPVOID source, DWORD offset, DWORD size, LPVOID *data)
{
    WmaSource &self = *(WmaSource *)source;
    if (size == 0)
    {
        return 0;
    }
    // Without data it would ask forever, so it gets zeros after the end
    self.m_data.assign(size, 0);
    *data = &self.m_data[0];
    if (!self.m_song.file.Seek(offset) || self.m_song.file.Read(&self.m_data[0], size) == 0)
    {
        self.m_is_past_end = true;
    }
    return size;
}

bool WmaSource::Open()
{
    if (!m_song.file.Open(Path()))
    {
        return false;
    }
    const WmaHeader header = ReadWmaHeader(m_song.file);
    m_song.tags = header.tags;
    m_milliseconds = header.milliseconds;
    WAVEFORMATEX format;
    memset(&format, 0, sizeof(format));
    return SUCCEEDED(WmaCreateInMemoryDecoderEx(GiveData, this, 0, &format, &m_decoder)) && SetFormat(format.nChannels, format.nSamplesPerSec);
}

bool WmaSource::Read(BYTE *data, DWORD size, DWORD &read)
{
    read = 0;
    if (m_is_past_end)
    {
        return !m_song.file.HasFailed();
    }
    XMEDIAPACKET packet;
    memset(&packet, 0, sizeof(packet));
    packet.pvBuffer = data;
    packet.dwMaxSize = size;
    packet.pdwCompletedSize = &read;
    return SUCCEEDED(m_decoder->Process(NULL, &packet)) && !m_song.file.HasFailed();
}

bool WmaSource::Seek(unsigned int milliseconds)
{
    DWORD actual = 0;
    if (milliseconds > m_milliseconds || FAILED(m_decoder->SeekToTime(milliseconds, &actual)))
    {
        return false;
    }
    m_is_past_end = false;
    return true;
}

SoundSource *OpenSong(const std::string &path)
{
    const std::string extension = ExtensionOf(path);
    if (extension == "mp3")
    {
        return new Mp3Source(path);
    }
    if (extension == "flac")
    {
        return new FlacSource(path);
    }
    if (extension == "ogg" || extension == "oga" || extension == "opus")
    {
        return new OggSongSource(path);
    }
    if (extension == "wav")
    {
        return new WavSource(path);
    }
    return new WmaSource(path);
}
