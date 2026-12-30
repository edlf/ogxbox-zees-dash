#ifndef AUDIO_CD_SCREEN_H_
#define AUDIO_CD_SCREEN_H_

#include "cd_tracks.h"
#include "dialog_presenter.h"
#include "keyboard.h"
#include "list_view.h"
#include "menu_runner.h"
#include "screen.h"
#include "song_player.h"
#include <vector>

struct AudioCdParts
{
    ScreenTools tools;
    MenuRunner &menus;
    Keyboard &keyboard;
};

// Plays the audio CD in the drive, and copies it to FLAC files
class AudioCdScreen : public Screen
{
  public:
    explicit AudioCdScreen(const AudioCdParts &parts);
    void Configure(const Layout *layout);
    void SetVolume(int percent)
    {
        m_player.SetVolume(percent);
    }
    // Where albums are copied to
    void SetMusicFolder(const std::string &folder)
    {
        m_music_folder = folder;
    }

    // Until it's left or the disc is taken out
    void Run();
    void Draw();
    bool IsPlaying() const
    {
        return m_playing >= 0;
    }

  private:
    void HandleButtons();
    // Its own instead of the music's, which is silent meanwhile
    void HandleMusicControl(MusicControl control);
    void PlayIfThere(int track);
    void Play(int track);
    void Stop();
    // The next track, or what went wrong
    void WatchPlayer();
    void WatchDisc();
    void AskWhatToCopy();
    void Copy(const std::vector<CdTrack> &tracks);
    bool ConfirmCopying(const std::vector<CdTrack> &tracks, const std::string &folder) const;
    bool ConfirmRoom(const std::vector<CdTrack> &tracks) const;
    void DrawTracks();
    void DrawDetails();

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    Keyboard &m_keyboard;
    const Layout *m_layout;

    std::string m_music_folder;
    std::vector<CdTrack> m_tracks;
    ListView m_list;
    SongPlayer m_player;
    int m_playing; // -1: none
    bool m_open;
    DWORD m_disc_tick;
};

#endif // AUDIO_CD_SCREEN_H_
