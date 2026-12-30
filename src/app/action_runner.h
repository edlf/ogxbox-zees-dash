#ifndef ACTION_RUNNER_H_
#define ACTION_RUNNER_H_

#include "action_result.h"
#include "audio_cd_screen.h"
#include "config_store.h"
#include "current_screen.h"
#include "disc_drive.h"
#include "drives.h"
#include "file_commands.h"
#include "file_manager_screen.h"
#include "file_picker.h"
#include "game_library.h"
#include "game_media.h"
#include "home_screen.h"
#include "keyboard.h"
#include "launcher.h"
#include "live_accounts_screen.h"
#include "menu_editor.h"
#include "menu_runner.h"
#include "network_services.h"
#include "partitions_screen.h"
#include "recent_games.h"
#include "saves_screen.h"
#include "settings_menu.h"
#include "soundtracks_screen.h"
#include "system_info_screen.h"

// Puts changed settings to use
class SettingsUser
{
  public:
    virtual ~SettingsUser()
    {
    }
    virtual void ApplySettings(const FtpSettings &old_ftp, const DashPreferences &old_preferences) = 0;
};

struct ActionParts
{
    ScreenTools tools;
    MenuRunner &menus;
    Keyboard &keyboard;
    CurrentScreen &screen;
    HomeScreen &home;
    FileManagerScreen &file_manager;
    TextEditor &editor;
    DriveFormatter &formatter;
    SavesScreen &saves;
    MusicQueue &music;
    MusicScreen &music_screen;
    VideoPlayer &videos;
    FilePicker &file_picker;
    ServersScreen &servers;
    SoundtracksScreen &soundtracks;
    AudioCdScreen &audio_cd;
    LiveAccountsScreen &live_accounts;
    PartitionsScreen &partitions;
    SystemInfoScreen &system_info;
    SettingsMenu &settings;
    SettingsUser &settings_user;
    MenuEditor &menu_editor;
    ConfigStore &config;
    GameLibrary &library;
    RecentGames &recent;
    Launcher &launcher;
    NetworkServices &network;
    Drives &drives;
};

// Does what the home screen's items and its menu say
class ActionRunner
{
  public:
    explicit ActionRunner(const ActionParts &parts);

    // A: opens a list or runs an item, after its password
    void Select(const MenuEntry &entry);
    // X
    void ShowRecent();
    // Y
    void ShowInformation(const MenuEntry &entry);
    // START, entry is NULL in an empty list
    void ShowContextMenu(const MenuEntry *entry);

    void OpenFileManager(const std::string &folder);
    // At a title's saves, or all games with an empty title_id
    void OpenSavedGames(const std::string &title_id);
    // What a button held at the start is for
    void RunShortcut(const std::string &action);
    // If the settings want its kind to be
    void OpenInsertedDisc();
    // Reads the open list's folders again
    void RefreshGames();

  private:
    MenuEntry RecentList() const;
    bool Unlock(const MenuEntry &entry);
    void OpenList(const MenuEntry &list);
    void ScanGames(const MenuEntry &list);
    ActionResult RunBatch(const MenuEntry &list);
    ActionResult RunItem(const MenuEntry &item, bool in_batch);
    ActionResult RunCommand(const MenuEntry &item);
    // Power, FTP and the tray
    ActionResult RunConsoleCommand(const MenuEntry &item);
    // The drives, the TV and modchips
    ActionResult RunSetupCommand(const MenuEntry &item);

    // game_regions as in Launcher::Launch()
    ActionResult LaunchItem(const MenuEntry &item, unsigned int game_regions = 0);
    void LaunchInTvMode(const MenuEntry &item);
    ActionResult Report(const std::string &problem);
    ActionResult OpenDisc();
    ActionResult OpenDiscOf(DiscKind kind);
    ActionResult ShowQuestion(const MenuEntry &item, bool in_batch);
    // What is typed is for the next items
    ActionResult AskForText(const MenuEntry &item);
    // A new text without a path
    ActionResult OpenTextEditor(const std::string &path);
    void OpenMusicPlayer(const std::string &path);
    // Without a path it asks for one after the other
    void PlayVideos(const std::string &path);
    // The music pauses meanwhile
    template <typename RunnableScreen> void RunScreenWithSound(RunnableScreen &screen);
    // Shows a screen that has a Run() until it closes
    template <typename RunnableScreen> void RunScreen(RunnableScreen &screen);
    ActionResult ChangeVideoMode(const MenuEntry &item);
    ActionResult SwitchX2Igr(bool on);
    void OpenSettings(bool only_themes);
    void Save(const FtpSettings &ftp, const DashPreferences &preferences);
    void UseNetwork(const NetSettings &network);
    // Can restart the dashboard or the console
    void UseEeprom(const EepromCopy &eeprom, const EepromCopy &old);
    // Nothing if there is a problem, which is told
    void RebootAfter(const std::string &problem);
    // False if it was declined or can't be written
    bool ChangeIdentity(const ConsoleIdentity &identity, const ConsoleIdentity &old);
    // The dashboard restarts to show them
    ActionResult TryVideo(const ConsoleVideo &video);
    void EditMenu(const MenuEntry *entry);
    void AssignShortcut(const MenuEntry &entry);
    void UseForDiscs(const MenuEntry &entry);
    void DownloadMedia(const GameMediaRequest &request);
    void DeleteGame(const MenuEntry &entry, const std::string &folder);

    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    Keyboard &m_keyboard;
    CurrentScreen &m_screen;
    HomeScreen &m_home;
    FileManagerScreen &m_file_manager;
    TextEditor &m_editor;
    DriveFormatter &m_formatter;
    SavesScreen &m_saves;
    MusicQueue &m_music;
    MusicScreen &m_music_screen;
    VideoPlayer &m_videos;
    FilePicker &m_file_picker;
    ServersScreen &m_servers;
    SoundtracksScreen &m_soundtracks;
    AudioCdScreen &m_audio_cd;
    LiveAccountsScreen &m_live_accounts;
    PartitionsScreen &m_partitions;
    SystemInfoScreen &m_system_info;
    SettingsMenu &m_settings;
    SettingsUser &m_settings_user;
    MenuEditor &m_menu_editor;
    ConfigStore &m_config;
    GameLibrary &m_library;
    RecentGames &m_recent;
    Launcher &m_launcher;
    NetworkServices &m_network;
    Drives &m_drives;
    FileCommands m_files;
    std::string m_typed; // InputBox's last
};

#endif // ACTION_RUNNER_H_
