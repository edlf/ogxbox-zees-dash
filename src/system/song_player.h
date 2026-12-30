#ifndef SONG_PLAYER_H_
#define SONG_PLAYER_H_

#include "sound_source.h"
#include <xtl.h>
#include <string>

// Plays a song on a thread of its own
class SongPlayer
{
  public:
    SongPlayer();
    ~SongPlayer();

    // A file IsSong() is true for, instead of what is playing
    void Play(const std::string &path);
    // The same for a song on an audio CD
    void Play(const CdTrack &track);
    void Stop();
    // Until the next song starts
    void SetPaused(bool paused)
    {
        m_paused = paused ? 1 : 0;
    }
    // Forward or back, not past the song's ends. Nothing for songs that can't.
    void Skip(int milliseconds);
    // Percent, for this song and the next ones
    void SetVolume(int percent)
    {
        m_volume = percent;
    }
    bool IsPaused() const
    {
        return m_paused != 0;
    }

    bool IsPlaying() const
    {
        return m_playing != 0;
    }
    // The last song couldn't be played (to its end)
    bool HasFailed() const
    {
        return m_failed != 0;
    }
    unsigned int Milliseconds() const
    {
        return (unsigned int)m_milliseconds;
    }
    // What the song says about itself, empty until it's open
    SongTags Tags() const;
    // How long it is, 0 if it isn't known
    unsigned int Length() const;

  private:
    static const LONG NO_SEEK = -1;

    SongPlayer(const SongPlayer &);
    SongPlayer &operator=(const SongPlayer &);

    // Deletes source once it was played
    void Start(SoundSource *source);
    static DWORD WINAPI PlayThread(LPVOID player);

    SoundSource *m_source;
    HANDLE m_thread; // NULL before the first song
    volatile LONG m_stop;
    volatile LONG m_paused;
    volatile LONG m_volume;
    volatile LONG m_opened; // m_source can be asked about the song
    volatile LONG m_playing;
    volatile LONG m_failed;
    volatile LONG m_milliseconds;
    volatile LONG m_seek_to; // Milliseconds, NO_SEEK when it's done
};

#endif // SONG_PLAYER_H_
