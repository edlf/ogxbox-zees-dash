#include "app.h"
#include "array_length.h"
#include "console_video.h"
#include "data_disc.h"
#include "languages.h"
#include "startup_shortcut.h"
#include "temperature.h"
#include "text_utils.h"
#include "xdevice_remote.h"
#include "translation.h"

static const DWORD CONTROLLER_WAIT_MS = 1000; // For the USB devices to be enumerated
static const DWORD STATUS_INTERVAL_MS = 2000;
static const DWORD TRAY_INTERVAL_MS = 500;
static const DWORD PICTURE_QUESTION_MS = 15 * 1000;

App::App()
    : m_screen(m_ui), m_dialogs(m_ui, m_input, m_screen), m_menus(m_ui, m_input, m_dialogs), m_keyboard(Tools()), m_network(m_drives, m_requests),
      m_launcher(LauncherParts{m_ui, *this, m_screen, m_drives, m_network, m_music}), m_home(m_ui), m_editor(PartsForFiles()),
      m_formatter(PartsForFiles(), *this), m_music_screen(MusicParts{Tools(), m_menus, m_drives, m_music, *this}), m_videos(VideoPlayerParts{Tools(), m_music}),
      m_file_manager(PartsForFiles(), FileViewers{m_editor, m_music_screen, m_videos, m_servers}, m_formatter), m_saves(SavesParts{Tools(), m_menus, m_drives}),
      m_soundtracks(SoundtracksParts{Tools(), m_menus, m_keyboard, m_music}), m_audio_cd(AudioCdParts{Tools(), m_menus, m_keyboard}),
      m_live_accounts(LiveAccountsParts{Tools(), m_menus, m_drives}), m_partitions(PartitionsParts{Tools(), m_drives, m_formatter}),
      m_system_info(SystemInfoParts{Tools(), m_drives, m_network}), m_file_picker(FilePickerParts{Tools(), m_screen, m_drives}),
      m_servers(ServersParts{PartsForFiles(), m_file_picker, m_config}), m_saver(ScreenSaverParts{Tools(), m_music}),
      m_entry_editor(EntryEditorParts{Tools(), m_menus, m_keyboard, m_file_picker}),
      m_menu_editor(MenuEditorParts{Tools(), m_menus, m_entry_editor, m_home, m_config, m_library}),
      m_settings(SettingsParts{MenuParts{Tools(), m_menus, m_keyboard}, m_music, m_sounds, m_file_picker, m_saver, m_drives}), m_actions(PartsForActions()),
      m_is_safe(false), m_status_tick(0), m_tray_tick(0), m_light(LED_AUTOMATIC), m_tray(TRAY_BUSY), m_settled_tray(TRAY_BUSY), m_disc_inserted(false),
      m_is_turning_off(false)
{
}

ScreenTools App::Tools()
{
    const ScreenTools tools = {m_ui, m_input, m_dialogs};
    return tools;
}

FileManagerParts App::PartsForFiles()
{
    const FileManagerParts parts = {Tools(), m_menus, m_keyboard, m_screen, m_drives, m_music};
    return parts;
}

ActionParts App::PartsForActions()
{
    const ActionParts parts = {Tools(),
                               m_menus,
                               m_keyboard,
                               m_screen,
                               m_home,
                               m_file_manager,
                               m_editor,
                               m_formatter,
                               m_saves,
                               m_music,
                               m_music_screen,
                               m_videos,
                               m_file_picker,
                               m_servers,
                               m_soundtracks,
                               m_audio_cd,
                               m_live_accounts,
                               m_partitions,
                               m_system_info,
                               m_settings,
                               *this,
                               m_menu_editor,
                               m_config,
                               m_library,
                               m_recent,
                               m_launcher,
                               m_network,
                               m_drives};
    return parts;
}

void App::Run()
{
    // The config and the console's own video settings, if a game had others, are in
    // the dashboard's folder or on E, so the drives come first; again once the
    // config says which
    m_drives.MountAll(false, false);
    RestoreVideoAfterGame();
    StartDevices();
    const SafeStart safe_start = ReadSafeStart(m_input);
    m_is_safe = safe_start.is_wanted;
    m_ui.Init(m_is_safe ? VIDEO_MODE_480I : Renderer::BestVideoMode());
    // For what is wrong with the settings
    UseLanguage(AUTOMATIC_LANGUAGE);
    std::string config_problem;
    m_config.Load(config_problem);
    const DashPreferences &preferences = m_config.Config().Preferences();
    UseLanguage(preferences.language);
    m_drives.MountAll(preferences.drive_f, preferences.drive_g);
    // The program before may have left another color
    m_light = preferences.light.normal;
    SetLed(m_light);
    Configure();
    m_recent.Load();
    m_tray = ReadTrayState();
    m_settled_tray = m_tray;
    KeepRunningOnEject();
    m_network.Start(m_config.Config().Ftp());
    m_network.SyncClock(preferences);
    m_input.SetPressListener(&m_sounds);
    UseStandard(safe_start.standard);

    const std::string shortcut = m_is_safe ? "" : FindHeldShortcut(m_input, preferences);
    m_input.WaitForRelease();
    m_idle.Use(GetTickCount());
    m_ui.SetFrameObserver(this);
    AskAboutPicture();
    AskStartupPassword();
    m_home.ShowMenu(m_config.Config().Menu());
    m_home.Update(); // Places the selection, a message can be in front from the start
    m_screen.Show(&m_home);
    UpdateStatus();
    if (!m_is_safe)
    {
        m_startup_music.Begin(preferences.music);
    }
    m_launcher.FadeIn();
    WarnAtStart(config_problem);
    if (!shortcut.empty())
    {
        m_actions.RunShortcut(shortcut);
    }

    while (true)
    {
        m_home.Preview().SetSilent(m_music.IsPlaying());
        m_home.Update();
        m_ui.BeginFrame();
        m_home.Draw();
        m_ui.EndFrame();
        if (m_input.Read())
        {
            HandleButtons();
        }
        OpenInsertedDisc();
    }
}

void App::StartDevices()
{
    XDEVICE_PREALLOC_TYPE devices[] = {
        {XDEVICE_TYPE_GAMEPAD, 4}, {XDEVICE_TYPE_MEMORY_UNIT, EXTERNAL_SLOTS}, {XDEVICE_TYPE_DEBUG_KEYBOARD, 1}, {XDEVICE_TYPE_IR_REMOTE, 1}};
    XInitDevices(ArrayLength(devices), devices);
    Sleep(CONTROLLER_WAIT_MS);
    m_input.OpenPresentDevices();
}

DashPreferences App::UsedPreferences()
{
    DashPreferences preferences = m_config.Config().Preferences();
    if (m_is_safe)
    {
        const DashPreferences defaults = DashConfig().Preferences();
        preferences.theme = defaults.theme;
        preferences.picture = defaults.picture;
        preferences.animations = defaults.animations;
        preferences.previews = defaults.previews;
        preferences.screen = defaults.screen;
        preferences.saver.kind = SAVER_CLOCK;
    }
    return preferences;
}

void App::UseStandard(VideoStandard standard)
{
    ConsoleVideo video = ReadConsoleVideo();
    if (standard == STANDARD_UNKNOWN || standard == video.standard)
    {
        return;
    }
    video.standard = standard;
    if (SaveConsoleVideo(video))
    {
        m_launcher.Restart();
    }
}

void App::Configure()
{
    const DashPreferences preferences = UsedPreferences();
    m_ui.SetTextSize(preferences.text_size);
    const Layout *layout = &m_ui.ScreenLayout();
    m_ui.SetTheme(Renderer::FindTheme(preferences.theme.c_str()));
    m_ui.SetPicture(preferences.picture);
    m_ui.SetPlacement(preferences.screen);
    m_dialogs.Configure(layout, preferences.animations);
    m_menus.Configure(layout);
    m_keyboard.Configure(layout);
    m_home.Configure(layout);
    m_home.Preview().SetMode(preferences.previews);
    m_home.SetHasRecent(preferences.menu.has_recent);
    m_editor.Configure(layout);
    m_file_manager.Configure(layout);
    m_saves.Configure(layout);
    m_music_screen.Configure(layout);
    m_videos.Configure(layout);
    UseMusicSettings();
    UseVolume(preferences.volume);
    m_idle.SetLimit(preferences.shutdown_minutes);
    m_soundtracks.Configure(layout);
    m_audio_cd.Configure(layout);
    m_live_accounts.Configure(layout);
    m_partitions.Configure(layout);
    m_system_info.Configure(layout);
    m_file_picker.Configure(layout);
    m_servers.Configure(layout);
    m_saver.Configure(layout);
    m_settings.Configure(layout);
    m_launcher.SetLightForPrograms(preferences.light.normal);
    m_system_info.SetFahrenheit(preferences.shows_fahrenheit);
    UpdateLight();
}

void App::WarnAtStart(const std::string &config_problem)
{
    if (!config_problem.empty())
    {
        m_dialogs.TellError(config_problem);
    }
    if (m_is_safe)
    {
        m_dialogs.Tell("Safe start",
                       "Back was held, so the picture is plain and the dashboard's own theme, screen position and videos aren't used until a "
                       "setting is changed or it's started again.");
    }
}

void App::AskStartupPassword()
{
    const StartupLock &lock = m_config.Config().Lock();
    if (lock.password.empty())
    {
        return;
    }
    const KeyboardRequest request = {"System password", "", 50, true};
    int wrong = 0;
    while (wrong < lock.max_tries)
    {
        std::string typed;
        const bool entered = m_keyboard.Run(request, typed);
        if (entered && typed == lock.password)
        {
            return;
        }
        if (entered)
        {
            wrong++;
            m_dialogs.TellError("The password you entered is incorrect.");
        }
    }
    m_dialogs.TellError("Too many wrong passwords. The Xbox turns off now.");
    m_launcher.ShutDown();
}

bool App::HandlePreviewButtons()
{
    EntryPreview &preview = m_home.Preview();
    const bool black = m_input.AnalogButton() == XINPUT_GAMEPAD_BLACK;
    const bool right_stick = (m_input.DigitalButtons() & XINPUT_GAMEPAD_RIGHT_THUMB) != 0;
    if (!m_input.AnyPressed() || (!preview.IsFullScreen() && !black && !right_stick))
    {
        return false;
    }
    m_input.WaitForRelease();
    if (black)
    {
        preview.Toggle();
    }
    else
    {
        // Any button leaves it
        preview.SetFullScreen(!preview.IsFullScreen());
    }
    return true;
}

// Of the DVD remote
void App::RunDigitShortcut(char digit)
{
    const std::string action = m_config.Config().Preferences().shortcuts[ShortcutOfDigit(digit - '0')];
    if (!action.empty())
    {
        m_home.Preview().Stop();
        m_actions.RunShortcut(action);
    }
}

void App::HandleButtons()
{
    const char digit = m_input.TypedCharacter();
    if (digit != 0)
    {
        RunDigitShortcut(digit);
        m_disc_inserted = false;
        return;
    }
    if (HandlePreviewButtons())
    {
        return;
    }
    const int analog = m_input.AnalogButton();
    const bool start = (m_input.DigitalButtons() & XINPUT_GAMEPAD_START) != 0;
    const bool back = (m_input.DigitalButtons() & XINPUT_GAMEPAD_BACK) != 0;
    if (analog < 0 && !start && !back)
    {
        m_home.HandleDirections(m_input.DigitalButtons());
        return;
    }
    m_input.WaitForRelease();
    m_home.Preview().Stop();

    // A copy: running it can change the menu
    const bool has_entry = m_home.HasSelection();
    const MenuEntry entry = has_entry ? m_home.Selected() : MenuEntry();
    if (start)
    {
        m_actions.ShowContextMenu(has_entry ? &entry : NULL);
    }
    else if (back || analog == XINPUT_GAMEPAD_B)
    {
        m_home.Back();
    }
    else if (analog == XINPUT_GAMEPAD_X)
    {
        m_actions.ShowRecent();
    }
    else if (analog == XINPUT_GAMEPAD_A && has_entry)
    {
        m_actions.Select(entry);
    }
    else if (analog == XINPUT_GAMEPAD_Y && has_entry)
    {
        m_actions.ShowInformation(entry);
    }
    // One inserted while something else was open doesn't start on the way back
    m_disc_inserted = false;
}

void App::UpdateStatus()
{
    const DWORD now = GetTickCount();
    if (m_status_tick != 0 && now - m_status_tick < STATUS_INTERVAL_MS)
    {
        return;
    }
    m_status_tick = now;
    std::string status = Say("Network: %1", m_network.DescribeAddress());
    if (m_network.HasAddress())
    {
        status += Say("    FTP: %1", m_network.DescribeFtp());
    }
    // Emulators don't have them
    const int cpu = ReadCpuTemperature();
    if (cpu > 0)
    {
        const bool fahrenheit = m_config.Config().Preferences().shows_fahrenheit;
        status += Say("    CPU %1    Board %2", DescribeTemperature(cpu, fahrenheit), DescribeTemperature(ReadBoardTemperature(), fahrenheit));
    }
    m_home.SetStatus(status);
    m_home.SetDrives(m_drives.HardDiskSpace());
}

// Only on the home screen, so it never interrupts a menu or a copy. Holding a
// trigger skips it, like in UnleashX.
void App::OpenInsertedDisc()
{
    if (!m_disc_inserted)
    {
        return;
    }
    m_disc_inserted = false;
    const bool skipped = m_input.AnalogButton() == XINPUT_GAMEPAD_LEFT_TRIGGER || m_input.AnalogButton() == XINPUT_GAMEPAD_RIGHT_TRIGGER;
    if (!skipped)
    {
        m_home.Preview().Stop();
        m_actions.OpenInsertedDisc();
    }
}

void App::AskAboutPicture()
{
    if (!IsVideoTrialPending())
    {
        return;
    }
    const std::string question = FormatText(Translated("Do you want to keep the new video settings? Without an answer the old ones come back in %d seconds."),
                                            (int)(PICTURE_QUESTION_MS / 1000));
    const bool keep = m_dialogs.AskForAWhile("Is the picture right?", question, PICTURE_QUESTION_MS);
    FinishVideoTrial(keep);
    if (!keep)
    {
        m_launcher.Restart();
    }
}

void App::OnFrameShown()
{
    UpdateLight();
    m_startup_music.Update(m_music);
    HandleMusicControl();
    m_music.Update();
    m_network.Update();
    UpdateStatus();
    if (m_dialogs.IsBusy())
    {
        m_idle.Use(GetTickCount());
        HandleTestRequest(m_requests.TakeTest());
        return;
    }
    m_drives.External().Update();
    WatchTray();
    HandleRemoteRequest();
    WatchForShutdown();
    WatchIdleTime();
}

void App::HandleMusicControl()
{
    const MusicControl control = m_input.TakeMusicControl();
    if (m_music.IsHeld())
    {
        return;
    }
    switch (control)
    {
    case MUSIC_CONTROL_PAUSE:
        m_music.TogglePause();
        break;
    case MUSIC_CONTROL_STOP:
        m_music.Stop();
        break;
    case MUSIC_CONTROL_NEXT_SONG:
        m_music.Next();
        break;
    case MUSIC_CONTROL_PREVIOUS_SONG:
        m_music.Previous();
        break;
    case MUSIC_CONTROL_NEXT_FOLDER:
        m_music.SkipFolder(1);
        break;
    case MUSIC_CONTROL_PREVIOUS_FOLDER:
        m_music.SkipFolder(-1);
        break;
    default:
        break;
    }
}

void App::WatchTray()
{
    const DWORD now = GetTickCount();
    if (now - m_tray_tick < TRAY_INTERVAL_MS)
    {
        return;
    }
    m_tray_tick = now;
    const TrayState tray = ReadTrayState();
    if (tray == m_tray)
    {
        return;
    }
    KeepRunningOnEject();
    m_tray = tray;
    ForgetDataDisc();
    if (tray != TRAY_BUSY)
    {
        // A disc that was there from the start wasn't inserted
        m_disc_inserted = (tray == TRAY_HAS_DISC && m_settled_tray != TRAY_BUSY && m_settled_tray != TRAY_HAS_DISC);
        m_settled_tray = tray;
        if (m_disc_inserted)
        {
            m_saver.Wake();
        }
        m_drives.RemountDvd();
    }
}

void App::UpdateLight()
{
    LightActivities activities;
    activities.is_active[LIGHT_COPYING] = m_dialogs.IsCopying();
    activities.is_active[LIGHT_BUSY] = m_dialogs.IsBusy();
    activities.is_active[LIGHT_FTP_RECEIVING] = m_network.IsFtpTransferring(FTP_RECEIVING);
    activities.is_active[LIGHT_FTP_SENDING] = m_network.IsFtpTransferring(FTP_SENDING);
    activities.is_active[LIGHT_SCREEN_SAVER] = m_saver.IsShowing();
    const LedColor light = ChooseLight(m_config.Config().Preferences().light, activities);
    if (light != m_light)
    {
        m_light = light;
        SetLed(light);
    }
}

bool App::IsWorking() const
{
    return m_network.IsFtpInUse() || m_music.IsPlaying() || m_soundtracks.IsPlaying() || m_audio_cd.IsPlaying();
}

// The countdown draws frames too, so this runs again while it's open
void App::WatchForShutdown()
{
    const DWORD now = GetTickCount();
    m_idle.Use(IsWorking() ? now : m_input.LastPressTick());
    if (m_is_turning_off || !m_idle.IsEnding(now))
    {
        return;
    }
    m_is_turning_off = true;
    const bool is_over = m_dialogs.CountDown("Turning off", "Nobody used the Xbox for a while. It turns off in %d seconds.", m_idle);
    m_is_turning_off = false;
    if (is_over)
    {
        m_launcher.ShutDown();
    }
    m_saver.Wake();
}

void App::WatchIdleTime()
{
    const int seconds = m_config.Config().Preferences().saver.seconds;
    if (m_saver.IsShowing() || m_is_turning_off || seconds == 0 || GetTickCount() - m_input.LastPressTick() < (DWORD)seconds * 1000)
    {
        return;
    }
    m_home.Preview().Stop();
    m_saver.Run(UsedPreferences().saver);
}

void App::HandleRemoteRequest()
{
    const RemoteRequest request = m_requests.Take();
    switch (request.kind)
    {
    case REMOTE_NONE:
        break;
    case REMOTE_LAUNCH:
        // Nobody may be in front of the screen to close a message
        m_launcher.Launch(request.argument);
        break;
    case REMOTE_REBOOT:
        m_launcher.Reboot();
        break;
    case REMOTE_POWER_CYCLE:
        m_launcher.PowerCycle();
        break;
    case REMOTE_SHUTDOWN:
        m_launcher.ShutDown();
        break;
    case REMOTE_DASHBOARD:
        m_launcher.StartDefaultDashboard();
        break;
    case REMOTE_TRAY_OPEN:
        OpenTray();
        break;
    case REMOTE_TRAY_CLOSE:
        CloseTray();
        break;
    case REMOTE_FTP_RESET:
        // It starts again by itself
        m_network.StopFtpForNow();
        break;
    case REMOTE_FTP_STOP:
        m_network.SetFtpWanted(false);
        break;
    case REMOTE_NET_RESET:
        m_network.UseSavedAddress();
        break;
    default:
        HandleTestRequest(request);
        break;
    }
}

#ifdef DASH_TEST_HOOKS

struct TestButton
{
    const char *name;
    int digital;
    int analog;
};

static const TestButton g_TestButtons[] = {
    {"UP", XINPUT_GAMEPAD_DPAD_UP, -1},
    {"DOWN", XINPUT_GAMEPAD_DPAD_DOWN, -1},
    {"LEFT", XINPUT_GAMEPAD_DPAD_LEFT, -1},
    {"RIGHT", XINPUT_GAMEPAD_DPAD_RIGHT, -1},
    {"START", XINPUT_GAMEPAD_START, -1},
    {"RS", XINPUT_GAMEPAD_RIGHT_THUMB, -1},
    {"BACK", XINPUT_GAMEPAD_BACK, -1},
    {"A", 0, XINPUT_GAMEPAD_A},
    {"B", 0, XINPUT_GAMEPAD_B},
    {"X", 0, XINPUT_GAMEPAD_X},
    {"Y", 0, XINPUT_GAMEPAD_Y},
    {"LT", 0, XINPUT_GAMEPAD_LEFT_TRIGGER},
    {"RT", 0, XINPUT_GAMEPAD_RIGHT_TRIGGER},
    {"BLACK", 0, XINPUT_GAMEPAD_BLACK},
    {"WHITE", 0, XINPUT_GAMEPAD_WHITE},
};

void App::HandleTestRequest(const RemoteRequest &request)
{
    if (request.kind == REMOTE_TEST_SCREENSHOT)
    {
        m_ui.SaveScreenshot(request.argument.c_str());
        return;
    }
    for (int i = 0; i < (int)ArrayLength(g_TestButtons); i++)
    {
        if (EqualsIgnoreCase(request.argument, g_TestButtons[i].name))
        {
            m_input.PressRemotely(g_TestButtons[i].digital, g_TestButtons[i].analog);
        }
    }
}

#else

void App::HandleTestRequest(const RemoteRequest &)
{
}

#endif

void App::UseMusicSettings()
{
    const MusicSettings &settings = m_config.Config().Preferences().music;
    m_music.Configure(settings.shuffle, settings.repeat);
    m_music_screen.SetSettings(settings);
    m_audio_cd.SetMusicFolder(settings.folder);
}

void App::UseVolume(const VolumeSettings &volume)
{
    m_sounds.SetVolume(volume.menu);
    m_music.SetVolume(volume.music);
    m_soundtracks.SetVolume(volume.music);
    m_audio_cd.SetVolume(volume.music);
    m_videos.SetVolume(volume.music);
    m_saver.SetVolume(volume.music);
    m_home.Preview().SetVolume(volume.music);
}

void App::ChangeMusicSettings(const MusicSettings &settings)
{
    DashPreferences preferences = m_config.Config().Preferences();
    preferences.music = settings;
    m_config.Config().SetPreferences(preferences);
    UseMusicSettings();
    std::string problem;
    if (!m_config.Save(problem))
    {
        m_dialogs.TellError(problem);
    }
}

void App::StopReadingDrives()
{
    m_startup_music.Cancel();
    m_music.Stop();
    m_network.StopFtpForNow();
}

void App::ApplySettings(const FtpSettings &old_ftp, const DashPreferences &old_preferences)
{
    const DashPreferences &preferences = m_config.Config().Preferences();
    m_is_safe = false;
    Configure();
    if (preferences.drive_f != old_preferences.drive_f || preferences.drive_g != old_preferences.drive_g)
    {
        StopReadingDrives();
        m_drives.MountAll(preferences.drive_f, preferences.drive_g);
        m_library.Forget();
    }
    if (!(m_config.Config().Ftp() == old_ftp))
    {
        m_network.Restart(m_config.Config().Ftp());
    }
    if (preferences.sync_clock != old_preferences.sync_clock || preferences.time_server != old_preferences.time_server)
    {
        m_network.SyncClock(preferences);
    }
}
