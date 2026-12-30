#ifndef SOUNDTRACKS_SCREEN_H_
#define SOUNDTRACKS_SCREEN_H_

#include "dialog_presenter.h"
#include "keyboard.h"
#include "list_view.h"
#include "menu_runner.h"
#include "music_queue.h"
#include "screen.h"
#include "song_player.h"
#include "soundtrack_copier.h"
#include "soundtrack_db.h"
#include <string>
#include <vector>

struct SoundtracksParts
{
    ScreenTools tools;
    MenuRunner &menus;
    Keyboard &keyboard;
    MusicQueue &music;
};

// The soundtracks copied from audio CDs with the Xbox dashboard, and each
// one's songs
class SoundtracksScreen : public Screen
{
  public:
    explicit SoundtracksScreen(const SoundtracksParts &parts);
    void Configure(const Layout *layout);
    void SetVolume(int percent)
    {
        m_player.SetVolume(percent);
    }

    void Run();
    void Draw();
    bool IsPlaying() const
    {
        return m_playing;
    }

  private:
    // NULL if there is none
    const Soundtrack *SelectedSoundtrack() const;
    // NULL in the list of soundtracks
    const SoundtrackSong *SelectedSong() const;
    ListView &OpenList()
    {
        return m_in_soundtrack ? m_song_list : m_soundtrack_list;
    }

    void Load();
    // After a change: false, and everything is read again, if it can't be saved
    bool Save();
    void ShowChanges();

    void HandleButtons();
    void OpenSelected();
    void GoBack();
    void ShowMenu();
    void ShowSoundtrackMenu();
    void ShowSongMenu();
    void Rename();
    void DeleteSoundtrack();
    void DeleteSong();
    void MoveSong(int step);
    void MarkSong();
    // The marked songs, or else the selected one
    std::vector<SoundtrackSong> SongsToCopy() const;
    void CopySongs(const std::vector<SoundtrackSong> &songs);

    bool IsPlaying(const SoundtrackSong &song) const;
    void PlaySong(int song);
    // The one step after the one that plays, if its soundtrack is open and has it
    void PlayNeighbor(int step);
    void HandleMusicControl(MusicControl control);
    void StopPlaying();
    // The next song, or what went wrong
    void WatchPlayer();

    void DrawList();
    void DrawDetails();

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    Keyboard &m_keyboard;
    MusicQueue &m_music;
    SoundtrackCopier m_copier;
    const Layout *m_layout;

    SoundtrackDb m_db;
    std::vector<Soundtrack> m_soundtracks;
    ListView m_soundtrack_list;
    ListView m_song_list;
    std::vector<bool> m_marked; // The open soundtrack's songs
    bool m_in_soundtrack;
    bool m_open;

    SongPlayer m_player;
    bool m_playing; // Until the player is done and it was noticed
    unsigned int m_playing_soundtrack;
    unsigned int m_playing_song;
};

#endif // SOUNDTRACKS_SCREEN_H_
