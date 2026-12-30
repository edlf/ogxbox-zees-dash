#ifndef VIDEO_H_
#define VIDEO_H_

#include <xtl.h>
#include <dsound.h>
#include <xmv.h>
#include "video_reader.h"
#include <string>

struct VideoRequest
{
    std::string path;
    int volume;   // Percent, 0 plays without sound
    bool repeats; // Over and over
};

// An .xmv video for Renderer::DrawVideo()
class Video
{
  public:
    Video();
    ~Video();

    // From the console's own drives only. False if it can't be played.
    bool Open(LPDIRECT3DDEVICE8 device, const VideoRequest &request);
    void Close();
    // Once a frame, so the picture changes when it's time
    void Advance();
    void TogglePause();
    // Forward or back, to a near picture where it can go on. It isn't paused then.
    void Skip(int milliseconds);
    bool IsPaused() const
    {
        return m_paused;
    }
    // Everything was shown, and it doesn't repeat
    bool HasEnded() const
    {
        return m_ended;
    }
    // It broke off, and is closed
    bool HasFailed() const
    {
        return m_has_failed;
    }
    unsigned int Milliseconds() const
    {
        return m_milliseconds;
    }
    // How long it is, 0 if it isn't known
    unsigned int Length() const
    {
        return m_index.Milliseconds();
    }

    // False until the first picture is there
    bool HasPicture() const
    {
        return m_shown >= 0;
    }
    LPDIRECT3DTEXTURE8 Picture() const
    {
        return m_pictures[m_shown];
    }
    int Width() const
    {
        return (int)m_size.Width;
    }
    int Height() const
    {
        return (int)m_size.Height;
    }

  private:
    static const int PICTURE_COUNT = 2; // One is shown while the next is made

    Video(const Video &);
    Video &operator=(const Video &);

    bool MakePictures(LPDIRECT3DDEVICE8 device);
    void PlaySound();
    void CloseDecoder();
    bool GoTo(const VideoStart &start);
    void EndOrRepeat();
    void Fail();

    std::string m_path;
    VideoIndex m_index;
    VideoReader *m_reader; // After a skip, otherwise the decoder reads the file
    XMVDecoder *m_decoder; // NULL: closed
    XMVVIDEO_DESC m_size;
    LPDIRECT3DTEXTURE8 m_pictures[PICTURE_COUNT];
    LPDIRECTSOUND m_sound; // NULL without sound
    int m_shown;           // -1 before the first
    bool m_repeats;
    bool m_paused;
    bool m_ended;
    bool m_has_failed;
    int m_volume;
    unsigned int m_start; // Of what the decoder plays
    unsigned int m_milliseconds;
};

#endif // VIDEO_H_
