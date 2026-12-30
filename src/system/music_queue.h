#ifndef MUSIC_QUEUE_H_
#define MUSIC_QUEUE_H_

#include "play_order.h"
#include "song.h"
#include "song_player.h"
#include <string>
#include <vector>

// The songs of the music player. They go on whatever screen is open.
class MusicQueue
{
  public:
    MusicQueue();
    void Configure(bool shuffle, RepeatMode repeat);
    void SetVolume(int percent)
    {
        m_player.SetVolume(percent);
    }

    // These, instead of what is playing
    void Play(const std::vector<Song> &songs, int first);
    void Stop();
    // If the song is that file, or in that folder: nothing can delete it while it's open
    void StopIn(const std::string &path);
    void TogglePause();
    // Forward or back within the song
    void Skip(int milliseconds)
    {
        m_player.Skip(milliseconds);
    }
    void Next();
    // To the start of the song, or the one before if it has just begun
    void Previous();
    // To the first song of the next folder, or of the one before
    void SkipFolder(int step);
    // Something else has sound: see MusicPause
    bool IsHeld() const
    {
        return m_is_held;
    }
    // Once a frame: goes on when a song ends
    void Update();

    // There is a song, even if it's paused
    bool HasSong() const
    {
        return m_has_song;
    }
    bool IsPlaying() const
    {
        return m_has_song && !m_player.IsPaused();
    }
    // Only if there is one
    const std::string &SongPath() const
    {
        return m_songs[m_order.Current()].path;
    }
    // What the file says, or else what is known otherwise. The title is never empty.
    SongTags Tags() const;
    unsigned int Milliseconds() const
    {
        return m_player.Milliseconds();
    }
    // 0 if it isn't known
    unsigned int Length() const
    {
        return m_player.Length();
    }
    // The song that was skipped for this one, if any
    const std::string &FailedPath() const
    {
        return m_failed_path;
    }

  private:
    friend class MusicPause;

    MusicQueue(const MusicQueue &);
    MusicQueue &operator=(const MusicQueue &);

    void PlayCurrent();
    void ForgetFailures();
    bool IsInFolder(const std::string &folder) const;
    // Stops after the last one, unless it goes round
    void Step(int step);

    std::vector<Song> m_songs;
    PlayOrder m_order;
    SongPlayer m_player;
    bool m_shuffle;
    RepeatMode m_repeat;
    bool m_has_song;
    bool m_is_held;
    std::string m_failed_path;
    size_t m_failures; // One after the other
    int m_direction;   // Past a song that fails
};

// Silence while something else has sound
class MusicPause
{
  public:
    explicit MusicPause(MusicQueue &music);
    // Goes on if it was playing
    ~MusicPause();

  private:
    MusicPause(const MusicPause &);
    MusicPause &operator=(const MusicPause &);

    MusicQueue &m_music;
    const bool m_was_playing;
    const bool m_was_held;
};

#endif // MUSIC_QUEUE_H_
