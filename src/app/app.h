#ifndef APP_H_
#define APP_H_

#include "action_runner.h"
#include "audio_cd_screen.h"
#include "config_store.h"
#include "current_screen.h"
#include "drives.h"
#include "entry_editor.h"
#include "file_manager_screen.h"
#include "file_picker.h"
#include "game_library.h"
#include "home_screen.h"
#include "idle_timer.h"
#include "keyboard.h"
#include "launcher.h"
#include "live_accounts_screen.h"
#include "menu_editor.h"
#include "menu_runner.h"
#include "menu_sounds.h"
#include "network_services.h"
#include "partitions_screen.h"
#include "recent_games.h"
#include "remote_requests.h"
#include "saves_screen.h"
#include "screen_saver.h"
#include "settings_menu.h"
#include "smc.h"
#include "soundtracks_screen.h"
#include "startup_music.h"
#include "system_info_screen.h"

// Startup, the home screen's loop, and what goes on whatever screen is open
class App : private FrameObserver, private SettingsUser, private MusicSettingsUser, private DriveReaders
{
  public:
    App();
    // Doesn't return
    void Run();

  private:
    ScreenTools Tools();
    FileManagerParts PartsForFiles();
    ActionParts PartsForActions();
    void Configure();
    void StartDevices();
    // The config's, without what could hide the picture after a safe start
    DashPreferences UsedPreferences();
    // The TV standard that was held, if there is one
    void UseStandard(VideoStandard standard);
    void WarnAtStart(const std::string &config_problem);
    // Shuts the console down after too many wrong passwords
    void AskStartupPassword();
    void HandleButtons();
    void RunDigitShortcut(char digit);
    // False if they weren't for the video
    bool HandlePreviewButtons();
    void UpdateStatus();
    // Of the settings that were just changed
    void AskAboutPicture();
    void OpenInsertedDisc();

    void OnFrameShown();
    void HandleMusicControl();
    void WatchTray();
    void UpdateLight();
    void WatchIdleTime();
    // True while the console works without anyone pressing a button
    bool IsWorking() const;
    void WatchForShutdown();
    void HandleRemoteRequest();
    void HandleTestRequest(const RemoteRequest &request);
    void StopReadingDrives();
    void ApplySettings(const FtpSettings &old_ftp, const DashPreferences &old_preferences);
    void ChangeMusicSettings(const MusicSettings &settings);
    void UseMusicSettings();
    void UseVolume(const VolumeSettings &volume);

    Renderer m_ui;
    GamepadInput m_input;
    MenuSounds m_sounds;
    CurrentScreen m_screen;
    DialogPresenter m_dialogs;
    MenuRunner m_menus;
    Keyboard m_keyboard;
    Drives m_drives;
    ConfigStore m_config;
    MusicQueue m_music;
    StartupMusic m_startup_music;
    RemoteRequests m_requests;
    NetworkServices m_network;
    Launcher m_launcher;
    GameLibrary m_library;
    RecentGames m_recent;
    HomeScreen m_home;
    TextEditor m_editor;
    DriveFormatter m_formatter;
    MusicScreen m_music_screen;
    VideoPlayer m_videos;
    FileManagerScreen m_file_manager;
    SavesScreen m_saves;
    SoundtracksScreen m_soundtracks;
    AudioCdScreen m_audio_cd;
    LiveAccountsScreen m_live_accounts;
    PartitionsScreen m_partitions;
    SystemInfoScreen m_system_info;
    FilePicker m_file_picker;
    ServersScreen m_servers;
    ScreenSaver m_saver;
    EntryEditor m_entry_editor;
    MenuEditor m_menu_editor;
    SettingsMenu m_settings;
    ActionRunner m_actions;

    bool m_is_safe; // Until a setting is changed
    DWORD m_status_tick;
    DWORD m_tray_tick;
    LedColor m_light; // Now
    TrayState m_tray;
    TrayState m_settled_tray; // The last that wasn't busy, or busy if none was yet
    bool m_disc_inserted; // And not looked at yet
    IdleTimer m_idle;
    bool m_is_turning_off; // Unless a button is pressed
};

#endif // APP_H_
