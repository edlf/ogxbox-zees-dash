#include <dsound.h>
#include <math.h>
#include <vector>
#include <xaudio2.h>

static IXAudio2 *start_audio()
{
    IXAudio2 *audio = NULL;
    IXAudio2MasteringVoice *speakers = NULL;
    if (FAILED(XAudio2Create(&audio)))
    {
        return NULL;
    }
    if (FAILED(audio->CreateMasteringVoice(&speakers)))
    {
        audio->Release();
        return NULL;
    }
    return audio;
}

// NULL if the PC has no sound
static IXAudio2 *audio()
{
    static IXAudio2 *const started = start_audio();
    return started;
}

static float gain_of(LONG volume)
{
    return powf(10.0f, volume / 2000.0f);
}

class SoundStream : public IDirectSoundStream, private IXAudio2VoiceCallback
{
  public:
    SoundStream() : m_voice(NULL), m_is_paused(false)
    {
    }
    bool Open(const WAVEFORMATEX &format)
    {
        return SUCCEEDED(audio()->CreateSourceVoice(&m_voice, &format, 0, XAUDIO2_DEFAULT_FREQ_RATIO, this)) && SUCCEEDED(m_voice->Start());
    }
    HRESULT Process(const XMEDIAPACKET *input, const XMEDIAPACKET *)
    {
        XAUDIO2_BUFFER buffer = {0};
        buffer.pAudioData = (const BYTE *)input->pvBuffer;
        buffer.AudioBytes = input->dwMaxSize;
        buffer.pContext = input->pdwStatus;
        return m_voice->SubmitSourceBuffer(&buffer);
    }
    void Flush()
    {
        m_voice->Stop();
        m_voice->FlushSourceBuffers();
        if (!m_is_paused)
        {
            m_voice->Start();
        }
    }
    void Discontinuity()
    {
    }
    void Pause(DWORD pause)
    {
        m_is_paused = (pause == DSSTREAMPAUSE_PAUSE);
        if (m_is_paused)
        {
            m_voice->Stop();
        }
        else
        {
            m_voice->Start();
        }
    }
    void SetVolume(LONG volume)
    {
        m_voice->SetVolume(gain_of(volume));
    }
    void Release()
    {
        if (m_voice != NULL)
        {
            m_voice->DestroyVoice();
        }
        delete this;
    }

  private:
    // On XAudio2's thread
    void STDMETHODCALLTYPE OnBufferEnd(void *status)
    {
        *(volatile DWORD *)status = (DWORD)XMEDIAPACKET_STATUS_SUCCESS;
    }
    void STDMETHODCALLTYPE OnBufferStart(void *)
    {
    }
    void STDMETHODCALLTYPE OnLoopEnd(void *)
    {
    }
    void STDMETHODCALLTYPE OnStreamEnd()
    {
    }
    void STDMETHODCALLTYPE OnVoiceError(void *, HRESULT)
    {
    }
    void STDMETHODCALLTYPE OnVoiceProcessingPassEnd()
    {
    }
    void STDMETHODCALLTYPE OnVoiceProcessingPassStart(UINT32)
    {
    }

    IXAudio2SourceVoice *m_voice;
    bool m_is_paused;
};

class SoundBuffer : public IDirectSoundBuffer
{
  public:
    explicit SoundBuffer(DWORD size) : m_voice(NULL), m_data(size)
    {
    }
    bool Open(const WAVEFORMATEX &format)
    {
        return SUCCEEDED(audio()->CreateSourceVoice(&m_voice, &format)) && SUCCEEDED(m_voice->Start());
    }
    HRESULT Lock(DWORD offset, DWORD size, void **data, DWORD *locked, void **, DWORD *, DWORD)
    {
        *data = &m_data[offset];
        *locked = size;
        return S_OK;
    }
    void SetVolume(LONG volume)
    {
        m_voice->SetVolume(gain_of(volume));
    }
    void SetCurrentPosition(DWORD)
    {
    }
    void Play(DWORD, DWORD, DWORD)
    {
        XAUDIO2_BUFFER buffer = {0};
        buffer.pAudioData = &m_data[0];
        buffer.AudioBytes = (UINT32)m_data.size();
        m_voice->Stop();
        m_voice->FlushSourceBuffers();
        m_voice->SubmitSourceBuffer(&buffer);
        m_voice->Start();
    }
    void Release()
    {
        if (m_voice != NULL)
        {
            m_voice->DestroyVoice();
        }
        delete this;
    }

  private:
    IXAudio2SourceVoice *m_voice;
    std::vector<BYTE> m_data;
};

HRESULT DirectSoundCreate(const GUID *, IDirectSound **sound, void *)
{
    static IDirectSound direct_sound;
    *sound = &direct_sound;
    return (audio() != NULL) ? S_OK : E_FAIL;
}

HRESULT DirectSoundCreateStream(const DSSTREAMDESC *description, IDirectSoundStream **stream)
{
    SoundStream *const opened = new SoundStream;
    if (!opened->Open(*description->lpwfxFormat))
    {
        opened->Release();
        return E_FAIL;
    }
    *stream = opened;
    return S_OK;
}

HRESULT DirectSoundCreateBuffer(const DSBUFFERDESC *description, IDirectSoundBuffer **buffer)
{
    SoundBuffer *const opened = new SoundBuffer(description->dwBufferBytes);
    if (!opened->Open(*description->lpwfxFormat))
    {
        opened->Release();
        return E_FAIL;
    }
    *buffer = opened;
    return S_OK;
}
