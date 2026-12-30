#ifndef DSOUND_H_
#define DSOUND_H_

// The Xbox's DirectSound, as far as the dashboard plays with it, on XAudio2

#include <windows.h>
#include <mmreg.h>

#define XMEDIAPACKET_STATUS_SUCCESS S_OK
#define XMEDIAPACKET_STATUS_PENDING E_PENDING
#define XMEDIAPACKET_STATUS_FAILURE E_FAIL

struct XMEDIAPACKET
{
    void *pvBuffer; // Has to stay until the status isn't pending any more
    DWORD dwMaxSize;
    DWORD *pdwCompletedSize;
    DWORD *pdwStatus;
};

struct DSSTREAMDESC
{
    DWORD dwMaxAttachedPackets;
    WAVEFORMATEX *lpwfxFormat;
};

struct DSBUFFERDESC
{
    DWORD dwSize;
    DWORD dwBufferBytes;
    WAVEFORMATEX *lpwfxFormat;
};

#define DSSTREAMPAUSE_RESUME 0
#define DSSTREAMPAUSE_PAUSE 1

class IDirectSound
{
  public:
    void Release()
    {
    }
};

class IDirectSoundStream
{
  public:
    virtual HRESULT Process(const XMEDIAPACKET *input, const XMEDIAPACKET *output) = 0;
    // Drops what wasn't played yet
    virtual void Flush() = 0;
    virtual void Discontinuity() = 0;
    virtual void Pause(DWORD pause) = 0;
    // In hundredths of a decibel, 0 is as it is
    virtual void SetVolume(LONG volume) = 0;
    virtual void Release() = 0;

  protected:
    virtual ~IDirectSoundStream()
    {
    }
};

class IDirectSoundBuffer
{
  public:
    virtual HRESULT Lock(DWORD offset, DWORD size, void **data, DWORD *locked, void **second_data, DWORD *second_locked, DWORD flags) = 0;
    virtual void SetVolume(LONG volume) = 0;
    virtual void SetCurrentPosition(DWORD position) = 0;
    // From the start
    virtual void Play(DWORD reserved, DWORD priority, DWORD flags) = 0;
    virtual void Release() = 0;

  protected:
    virtual ~IDirectSoundBuffer()
    {
    }
};

typedef IDirectSound *LPDIRECTSOUND;
typedef IDirectSoundStream *LPDIRECTSOUNDSTREAM;
typedef IDirectSoundBuffer *LPDIRECTSOUNDBUFFER;

HRESULT DirectSoundCreate(const GUID *device, IDirectSound **sound, void *outer);
HRESULT DirectSoundCreateStream(const DSSTREAMDESC *description, IDirectSoundStream **stream);
HRESULT DirectSoundCreateBuffer(const DSBUFFERDESC *description, IDirectSoundBuffer **buffer);
inline void DirectSoundDoWork()
{
}

// There is no .wma decoder: those songs don't open
class XWmaFileMediaObject
{
  public:
    HRESULT Process(const XMEDIAPACKET *, const XMEDIAPACKET *)
    {
        return E_NOTIMPL;
    }
    HRESULT SeekToTime(DWORD, DWORD *)
    {
        return E_NOTIMPL;
    }
    void Release()
    {
    }
};

typedef DWORD(CALLBACK *LPFNWMAXMODATACALLBACK)(LPVOID context, DWORD offset, DWORD size, LPVOID *data);

inline HRESULT WmaCreateInMemoryDecoderEx(LPFNWMAXMODATACALLBACK, LPVOID, DWORD, WAVEFORMATEX *, XWmaFileMediaObject **)
{
    return E_NOTIMPL;
}

#endif // DSOUND_H_
