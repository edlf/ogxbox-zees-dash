#include "video.h"
#include "archive_file.h"
#include "volume.h"
#include <string.h>

static const DWORD MAX_WIDTH = 1280;
static const DWORD MAX_HEIGHT = 720;

Video::Video()
    : m_reader(NULL), m_decoder(NULL), m_sound(NULL), m_shown(-1), m_repeats(false), m_paused(false), m_ended(false), m_has_failed(false), m_volume(0),
      m_start(0), m_milliseconds(0)
{
    memset(&m_size, 0, sizeof(m_size));
    memset(m_pictures, 0, sizeof(m_pictures));
}

Video::~Video()
{
    Close();
}

bool Video::Open(LPDIRECT3DDEVICE8 device, const VideoRequest &request)
{
    Close();
    FileSource file;
    const DWORD flags = XMVFLAG_SYNC_ON_NEXT_VBLANK | (request.repeats ? XMVFLAG_FULL_LOOP : 0);
    if (!file.Open(request.path) || !m_index.Read(file) || FAILED(XMVDecoder_CreateDecoderForFile(flags, request.path.c_str(), &m_decoder)))
    {
        m_decoder = NULL;
        return false;
    }
    m_decoder->GetVideoDescriptor(&m_size);
    if (!MakePictures(device))
    {
        Close();
        return false;
    }
    m_repeats = request.repeats;
    m_path = request.path;
    m_volume = request.volume;
    PlaySound();
    return true;
}

// The decoder needs them exactly as large as the video
bool Video::MakePictures(LPDIRECT3DDEVICE8 device)
{
    bool made = m_size.Width > 0 && m_size.Height > 0 && m_size.Width <= MAX_WIDTH && m_size.Height <= MAX_HEIGHT;
    for (int i = 0; i < PICTURE_COUNT && made; i++)
    {
        made = SUCCEEDED(device->CreateTexture(m_size.Width, m_size.Height, 1, 0, D3DFMT_YUY2, 0, &m_pictures[i]));
    }
    return made;
}

// If it doesn't work the video plays without it
void Video::PlaySound()
{
    if (m_volume == 0 || m_size.AudioStreamCount == 0 || FAILED(DirectSoundCreate(NULL, &m_sound, NULL)))
    {
        m_sound = NULL;
        return;
    }
    m_decoder->EnableAudioStream(0, 0, NULL, NULL);
    for (DWORD i = 0; i < m_size.AudioStreamCount; i++)
    {
        IDirectSoundStream *stream = NULL;
        m_decoder->GetAudioStream(i, &stream);
        if (stream != NULL)
        {
            stream->SetVolume(VolumeLevel(m_volume));
        }
    }
}

void Video::CloseDecoder()
{
    if (m_decoder != NULL)
    {
        m_decoder->CloseDecoder();
        m_decoder = NULL;
    }
    delete m_reader;
    m_reader = NULL;
    if (m_sound != NULL)
    {
        DirectSoundDoWork();
        m_sound->Release();
        m_sound = NULL;
    }
}

void Video::Close()
{
    CloseDecoder();
    for (int i = 0; i < PICTURE_COUNT; i++)
    {
        if (m_pictures[i] != NULL)
        {
            m_pictures[i]->Release();
            m_pictures[i] = NULL;
        }
    }
    m_shown = -1;
    m_paused = false;
    m_ended = false;
    m_has_failed = false;
    m_start = 0;
    m_milliseconds = 0;
}

void Video::Fail()
{
    Close();
    m_has_failed = true;
}

bool Video::GoTo(const VideoStart &start)
{
    CloseDecoder();
    m_reader = new VideoReader;
    m_decoder = m_reader->Open(m_path, m_index, start);
    if (m_decoder == NULL)
    {
        return false;
    }
    m_start = start.milliseconds;
    m_milliseconds = m_start;
    m_paused = false;
    PlaySound();
    return true;
}

void Video::Skip(int milliseconds)
{
    FileSource file;
    if (m_decoder == NULL || m_ended || !file.Open(m_path))
    {
        return;
    }
    VideoSeeker seeker(file, m_index);
    VideoStart start;
    const int target = max(0, (int)m_milliseconds + milliseconds);
    const bool found = (milliseconds > 0) ? seeker.FindAfter(target, start) : seeker.FindBefore(target, start);
    if (found && !GoTo(start))
    {
        Fail();
    }
}

void Video::TogglePause()
{
    if (m_decoder == NULL)
    {
        return;
    }
    m_paused = !m_paused;
    for (DWORD i = 0; i < m_size.AudioStreamCount && m_sound != NULL; i++)
    {
        IDirectSoundStream *stream = NULL;
        m_decoder->GetAudioStream(i, &stream);
        if (stream != NULL)
        {
            stream->Pause(m_paused ? DSSTREAMPAUSE_PAUSE : DSSTREAMPAUSE_RESUME);
        }
    }
}

void Video::EndOrRepeat()
{
    if (m_repeats)
    {
        m_decoder->Reset();
    }
    else
    {
        m_ended = true;
    }
}

void Video::Advance()
{
    if (m_decoder == NULL || m_ended)
    {
        return;
    }
    if (m_sound != NULL)
    {
        DirectSoundDoWork();
    }
    if (m_paused)
    {
        return;
    }
    const int next = (m_shown + 1) % PICTURE_COUNT;
    LPDIRECT3DSURFACE8 surface = NULL;
    XMVRESULT result = XMV_NOFRAME;
    DWORD time = 0;
    m_pictures[next]->GetSurfaceLevel(0, &surface);
    const HRESULT decoded = m_decoder->GetNextFrame(surface, &result, &time);
    surface->Release();
    if (FAILED(decoded) || result == XMV_FAIL)
    {
        Fail();
    }
    else if (result == XMV_NEWFRAME)
    {
        m_shown = next;
        m_milliseconds = m_start + time;
    }
    else if (result == XMV_ENDOFFILE)
    {
        EndOrRepeat();
    }
}
