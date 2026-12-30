#ifndef FILE_MANAGER_SCREEN_H_
#define FILE_MANAGER_SCREEN_H_

#include "drive_formatter.h"
#include "file_actions.h"
#include "file_manager_parts.h"
#include "file_pane.h"
#include "model_viewer.h"
#include "music_screen.h"
#include "picture_viewer.h"
#include "screen.h"
#include "servers_screen.h"
#include "text_editor.h"
#include "video_player.h"
#include <string>

enum FileMenuItem : int;

// What it opens files with
struct FileViewers
{
    TextEditor &editor;
    MusicScreen &music;
    VideoPlayer &videos;
    ServersScreen &servers;
};

// Two panes, each a folder, an archive or the list of drives. Side by side, or
// one of them in all the room.
class FileManagerScreen : public Screen
{
  public:
    FileManagerScreen(const FileManagerParts &parts, const FileViewers &viewers, DriveFormatter &formatter);
    void Configure(const Layout *layout);
    // Whether the menu has it

    // The left pane at folder, if there is one. Returns the xbe to launch,
    // empty when it's just closed.
    std::string Run(const std::string &folder);
    void Draw();

  private:
    FilePane &Active()
    {
        return m_panes[m_active];
    }
    FilePane &Other()
    {
        return m_panes[1 - m_active];
    }
    // Why a pane couldn't show something. Nothing if it's empty.
    void TellProblem(const std::string &problem);
    void Reload();
    // A memory unit or USB drive came or went
    void HandleButtons();
    void HandleAnalogButton(int button);
    void OpenSelected();
    void OpenFile(const std::string &path);
    void OpenArchive(const std::string &path);
    // A picture, video or model and the folder's others
    template <typename Viewer> void ShowWithOthers(Viewer &viewer, const std::string &path);
    void PlayMusic(const std::string &path);
    void EditText(const std::string &path);
    void EditNewText();
    // B in the list of drives leaves
    void GoUp();

    void ShowMenu();
    void HandleMenuChoice(FileMenuItem choice);
    void AskOrder();
    void FormatSelectedDrive();

    ListArea PaneArea(int pane) const;

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    CurrentScreen &m_screen;
    const Drives &m_drives;
    FileActions m_actions;
    DriveFormatter &m_formatter;
    TextEditor &m_editor;
    MusicScreen &m_music;
    VideoPlayer &m_videos;
    ServersScreen &m_servers;
    PictureViewer m_pictures;
    ModelViewer m_models;
    const Layout *m_layout;
    FilePane m_panes[2];
    int m_active;
    bool m_is_wide; // Only the active pane is there
    bool m_open;
    std::string m_launch;
};

#endif // FILE_MANAGER_SCREEN_H_
