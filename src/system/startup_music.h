#ifndef STARTUP_MUSIC_H_
#define STARTUP_MUSIC_H_

#include "dash_config.h"
#include "music_queue.h"
#include "file_search.h"

// The music that starts with the dashboard. Its songs are looked for on a thread.
class StartupMusic
{
  public:
    StartupMusic();
    ~StartupMusic();

    void Begin(const MusicSettings &settings);
    // Once a frame: plays the songs once they are found and nothing else has
    // sound, unless others play already
    void Update(MusicQueue &music);
    // Before the drives change
    void Cancel();

  private:
    StartupMusic(const StartupMusic &);
    StartupMusic &operator=(const StartupMusic &);

    static DWORD WINAPI SearchThread(LPVOID startup_music);
    void Search();

    MusicSettings m_settings;
    HANDLE m_thread; // NULL when there is nothing to do
    FileSearch m_search;
    std::vector<Song> m_songs;
};

#endif // STARTUP_MUSIC_H_
