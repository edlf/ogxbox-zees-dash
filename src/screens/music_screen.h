#ifndef MUSIC_SCREEN_H_
#define MUSIC_SCREEN_H_

#include "current_screen.h"
#include "dash_config.h"
#include "file_pane.h"
#include "image.h"
#include "menu_runner.h"
#include "music_queue.h"
#include "screen.h"
#include <string>

// Saves them, and puts them to use
class MusicSettingsUser
{
  public:
    virtual ~MusicSettingsUser()
    {
    }
    virtual void ChangeMusicSettings(const MusicSettings &settings) = 0;
};

struct MusicParts
{
    ScreenTools tools;
    MenuRunner &menus;
    const Drives &drives;
    MusicQueue &music;
    MusicSettingsUser &settings_user;
};

// The music player: the folders with songs on the left, the song that plays on
// the right. The music goes on when it's left.
class MusicScreen : public Screen
{
  public:
    explicit MusicScreen(const MusicParts &parts);
    void Configure(const Layout *layout);
    void SetSettings(const MusicSettings &settings)
    {
        m_settings = settings;
    }

    // Opens a folder, or plays a song and those after it in its folder. Empty: where
    // the music plays, or the music folder.
    void Run(const std::string &path);
    void Draw();

  private:
    void OpenStart(const std::string &path);
    // The folder of a file, with the file selected
    void OpenFolderOf(const std::string &path);
    void TellProblem(const std::string &problem);

    void HandleButtons();
    void HandleAnalogButton(int button);
    void OpenSelected();
    // B in the list of drives leaves
    void GoUp();
    void PlaySelected();
    void PlayFolder();
    void ShowMenu();
    void ChangeSettings(const MusicSettings &settings);

    // The picture in the song's folder, when it's another folder
    void UpdateCover();
    void DrawSongs();
    void DrawPlaying();
    void DrawProgress(int top);

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    MusicQueue &m_music;
    MusicSettingsUser &m_settings_user;
    const Layout *m_layout;
    MusicSettings m_settings;
    FilePane m_pane;
    Image m_cover;
    std::string m_cover_folder;
    bool m_open;
};

#endif // MUSIC_SCREEN_H_
