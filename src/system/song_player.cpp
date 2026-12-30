#include "song_player.h"
#include "song_files.h"
#include "volume.h"
#include <dsound.h>

// Decoded sound waits in packets, about three quarters of a second in all
static const int PACKET_COUNT = 8;
static const DWORD PACKET_SIZE = 16384; // A multiple of what the decoder makes at a time
static const DWORD POLL_MS = 10;
static const DWORD PLAYER_STACK = 131072; // Opus needs 45 KB

// A song being played
class SongStream
{
  public:
    // source must outlive it
    explicit SongStream(SoundSource &source);
    ~SongStream();
    bool Open();
    // Fills the packets that were played. False once it's over.
    bool Continue();
    void SetPaused(bool paused);
    void SetVolume(int percent);
    void Seek(unsigned int milliseconds);
    bool HasFailed() const
    {
        return m_failed;
    }
    unsigned int Milliseconds() const;

  private:
    SongStream(const SongStream &);
    SongStream &operator=(const SongStream &);

    bool Fill(int packet);
    bool IsAnyPending() const;

    SoundSource &m_source;
    LPDIRECTSOUND m_sound;
    LPDIRECTSOUNDSTREAM m_stream;
    BYTE *m_buffer;
    DWORD m_statuses[PACKET_COUNT];
    int m_next; // The packets are played in turn
    unsigned long long m_queued;
    bool m_paused;
    int m_volume;
    bool m_ended; // Everything is decoded
    bool m_failed;
};

SongStream::SongStream(SoundSource &source)
    : m_source(source), m_sound(NULL), m_stream(NULL), m_buffer(NULL), m_next(0), m_queued(0), m_paused(false), m_volume(100), m_ended(false), m_failed(false)
{
    for (int i = 0; i < PACKET_COUNT; i++)
    {
        m_statuses[i] = (DWORD)XMEDIAPACKET_STATUS_SUCCESS;
    }
}

SongStream::~SongStream()
{
    if (m_stream != NULL)
    {
        m_stream->Flush();
        m_stream->Release();
    }
    if (m_sound != NULL)
    {
        DirectSoundDoWork();
        m_sound->Release();
    }
    if (m_buffer != NULL)
    {
        XPhysicalFree(m_buffer);
    }
}

bool SongStream::Open()
{
    if (!m_source.Open())
    {
        return false;
    }
    DSSTREAMDESC description;
    memset(&description, 0, sizeof(description));
    description.dwMaxAttachedPackets = PACKET_COUNT;
    description.lpwfxFormat = const_cast<WAVEFORMATEX *>(&m_source.Format());
    m_buffer = (BYTE *)XPhysicalAlloc(PACKET_COUNT * PACKET_SIZE, MAXULONG_PTR, 0, PAGE_READWRITE);
    return m_buffer != NULL && SUCCEEDED(DirectSoundCreate(NULL, &m_sound, NULL)) && SUCCEEDED(DirectSoundCreateStream(&description, &m_stream));
}

bool SongStream::Fill(int packet)
{
    DWORD size = 0;
    BYTE *buffer = m_buffer + packet * PACKET_SIZE;
    if (!m_source.Read(buffer, PACKET_SIZE, size))
    {
        m_failed = true;
        return false;
    }
    if (size == 0)
    {
        return false;
    }
    XMEDIAPACKET data;
    memset(&data, 0, sizeof(data));
    m_statuses[packet] = (DWORD)XMEDIAPACKET_STATUS_PENDING;
    data.pvBuffer = buffer;
    data.dwMaxSize = size;
    data.pdwStatus = &m_statuses[packet];
    if (FAILED(m_stream->Process(&data, NULL)))
    {
        m_statuses[packet] = (DWORD)XMEDIAPACKET_STATUS_FAILURE;
        m_failed = true;
        return false;
    }
    m_queued += size;
    return true;
}

bool SongStream::Continue()
{
    DirectSoundDoWork();
    while (!m_ended && m_statuses[m_next] != (DWORD)XMEDIAPACKET_STATUS_PENDING)
    {
        if (Fill(m_next))
        {
            m_next = (m_next + 1) % PACKET_COUNT;
        }
        else
        {
            m_ended = true;
            m_stream->Discontinuity();
        }
    }
    return IsAnyPending() || !m_ended;
}

bool SongStream::IsAnyPending() const
{
    for (int i = 0; i < PACKET_COUNT; i++)
    {
        if (m_statuses[i] == (DWORD)XMEDIAPACKET_STATUS_PENDING)
        {
            return true;
        }
    }
    return false;
}

void SongStream::SetPaused(bool paused)
{
    if (paused != m_paused)
    {
        m_stream->Pause(paused ? DSSTREAMPAUSE_PAUSE : DSSTREAMPAUSE_RESUME);
        m_paused = paused;
    }
}

void SongStream::SetVolume(int percent)
{
    if (percent != m_volume)
    {
        m_stream->SetVolume(VolumeLevel(percent));
        m_volume = percent;
    }
}

void SongStream::Seek(unsigned int milliseconds)
{
    if (!m_source.Seek(milliseconds))
    {
        return;
    }
    m_stream->Flush();
    m_paused = false; // It isn't any more
    while (IsAnyPending())
    {
        DirectSoundDoWork();
        Sleep(1);
    }
    m_next = 0;
    m_ended = false;
    m_queued = (unsigned long long)milliseconds * m_source.Format().nAvgBytesPerSec / 1000;
}

// To the start of the packet that is heard
unsigned int SongStream::Milliseconds() const
{
    int waiting = 0;
    for (int i = 0; i < PACKET_COUNT; i++)
    {
        waiting += (m_statuses[i] == (DWORD)XMEDIAPACKET_STATUS_PENDING) ? 1 : 0;
    }
    const unsigned long long ahead = (unsigned long long)waiting * PACKET_SIZE;
    return (m_queued <= ahead) ? 0 : (unsigned int)((m_queued - ahead) * 1000 / m_source.Format().nAvgBytesPerSec);
}

SongPlayer::SongPlayer()
    : m_source(NULL), m_thread(NULL), m_stop(0), m_paused(0), m_volume(100), m_opened(0), m_playing(0), m_failed(0), m_milliseconds(0), m_seek_to(NO_SEEK)
{
}

SongPlayer::~SongPlayer()
{
    Stop();
}

void SongPlayer::Play(const std::string &path)
{
    Start(OpenSong(path));
}

void SongPlayer::Play(const CdTrack &track)
{
    Start(new CdTrackSource(track));
}

void SongPlayer::Start(SoundSource *source)
{
    Stop();
    m_source = source;
    m_stop = 0;
    m_paused = 0;
    m_failed = 0;
    m_milliseconds = 0;
    m_seek_to = NO_SEEK;
    m_playing = 1;
    m_thread = CreateThread(NULL, PLAYER_STACK, PlayThread, this, 0, NULL);
    if (m_thread == NULL)
    {
        m_playing = 0;
        m_failed = 1;
    }
}

void SongPlayer::Skip(int milliseconds)
{
    const LONG length = (LONG)Length();
    if (length == 0)
    {
        return;
    }
    const LONG from = (m_seek_to != NO_SEEK) ? m_seek_to : m_milliseconds;
    m_seek_to = max(0, min(from + milliseconds, length - 1));
}

void SongPlayer::Stop()
{
    if (m_thread != NULL)
    {
        m_stop = 1;
        m_source->Stop();
        WaitForSingleObject(m_thread, INFINITE);
        CloseHandle(m_thread);
        m_thread = NULL;
    }
    m_opened = 0;
    delete m_source;
    m_source = NULL;
}

SongTags SongPlayer::Tags() const
{
    return m_opened ? m_source->Tags() : SongTags();
}

unsigned int SongPlayer::Length() const
{
    return m_opened ? m_source->Milliseconds() : 0;
}

DWORD WINAPI SongPlayer::PlayThread(LPVOID player)
{
    SongPlayer &self = *(SongPlayer *)player;
    // The sound must not wait for the screen
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    SongStream stream(*self.m_source);
    const bool failed = !stream.Open();
    self.m_opened = failed ? 0 : 1;
    if (!failed)
    {
        stream.SetVolume(self.m_volume);
    }
    while (!failed && !self.m_stop && stream.Continue())
    {
        stream.SetVolume(self.m_volume);
        const LONG seek_to = InterlockedExchange((LONG *)&self.m_seek_to, NO_SEEK);
        if (seek_to != NO_SEEK)
        {
            stream.Seek((unsigned int)seek_to);
        }
        stream.SetPaused(self.m_paused != 0);
        self.m_milliseconds = (LONG)stream.Milliseconds();
        Sleep(POLL_MS);
    }
    self.m_failed = (failed || stream.HasFailed()) ? 1 : 0;
    self.m_playing = 0;
    return 0;
}
