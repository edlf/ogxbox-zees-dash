#include "action_runner.h"
#include "array_length.h"
#include "console_audio.h"
#include "console_network.h"
#include "disk_key_warning.h"
#include "eeprom_store.h"
#include "files.h"
#include "game_folders.h"
#include "hard_disk_setup.h"
#include "menu_action.h"
#include "modchip.h"
#include "path_utils.h"
#include "setting_labels.h"
#include "smc.h"
#include "text_utils.h"
#include "xbe_file.h"
#include "translation.h"

static const size_t TYPED_TEXT_MAX = 64;

ActionRunner::ActionRunner(const ActionParts &parts)
    : m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_keyboard(parts.keyboard), m_screen(parts.screen), m_home(parts.home),
      m_file_manager(parts.file_manager), m_editor(parts.editor), m_formatter(parts.formatter), m_saves(parts.saves), m_music(parts.music),
      m_music_screen(parts.music_screen), m_videos(parts.videos), m_file_picker(parts.file_picker), m_servers(parts.servers), m_soundtracks(parts.soundtracks),
      m_audio_cd(parts.audio_cd), m_live_accounts(parts.live_accounts), m_partitions(parts.partitions), m_system_info(parts.system_info),
      m_settings(parts.settings), m_settings_user(parts.settings_user), m_menu_editor(parts.menu_editor), m_config(parts.config), m_library(parts.library),
      m_recent(parts.recent), m_launcher(parts.launcher), m_network(parts.network), m_drives(parts.drives),
      m_files(FileCommandParts{parts.tools.dialogs, parts.drives, parts.formatter})
{
}

void ActionRunner::Select(const MenuEntry &entry)
{
    if (!Unlock(entry))
    {
        return;
    }
    if (!entry.is_list)
    {
        RunItem(entry, false);
    }
    else if (entry.batch)
    {
        RunBatch(entry);
    }
    else
    {
        OpenList(entry);
    }
}

// Asks until the password is right or the keyboard is cancelled
bool ActionRunner::Unlock(const MenuEntry &entry)
{
    const KeyboardRequest request = {Say("Password for %1", entry.text), "", ENTRY_TEXT_MAX, true};
    std::string typed;
    while (typed != entry.password)
    {
        if (!m_keyboard.Run(request, typed))
        {
            return false;
        }
        if (typed != entry.password)
        {
            m_dialogs.TellError("The password you entered is incorrect.");
        }
    }
    return true;
}

void ActionRunner::ScanGames(const MenuEntry &list)
{
    if (!m_library.HasAll(list))
    {
        GameScan scan(m_library, list);
        m_dialogs.RunProgress(scan, Say("Reading %1", list.text));
    }
}

void ActionRunner::OpenList(const MenuEntry &list)
{
    ScanGames(list);
    m_home.Open(list, m_library.Entries(list));
}

void ActionRunner::RefreshGames()
{
    const MenuEntry list = m_home.OpenList();
    m_library.Forget();
    ScanGames(list);
    m_home.Refill(m_home.LevelCount() - 1, list, m_library.Entries(list));
}

MenuEntry ActionRunner::RecentList() const
{
    MenuEntry list;
    list.is_list = true;
    list.text = Translated("Recent");
    list.sorted = false;
    list.entries = m_recent.Entries();
    return list;
}

void ActionRunner::ShowRecent()
{
    const MenuEntry list = RecentList();
    if (m_config.Config().Preferences().menu.has_recent && m_home.OpenList().text != list.text)
    {
        m_home.Open(list, list.entries);
    }
}

ActionResult ActionRunner::Report(const std::string &problem)
{
    return ReportProblem(m_dialogs, problem);
}

// Items in the order they're written, until one fails. Saying no skips the
// rest of the list it's in.
ActionResult ActionRunner::RunBatch(const MenuEntry &list)
{
    for (size_t i = 0; i < list.entries.size(); i++)
    {
        const MenuEntry &entry = list.entries[i];
        if (!Unlock(entry))
        {
            return RESULT_FAILED;
        }
        const ActionResult result = entry.is_list ? RunBatch(entry) : RunItem(entry, true);
        if (result == RESULT_DECLINED)
        {
            return RESULT_DONE;
        }
        if (result == RESULT_FAILED)
        {
            m_dialogs.TellError(Say("\"%1\" stopped at \"%2\".", list.text, entry.text));
            return RESULT_FAILED;
        }
    }
    return RESULT_DONE;
}

ActionResult ActionRunner::RunItem(const MenuEntry &original, bool in_batch)
{
    MenuEntry item = original;
    if (LacksTypedText(original.first_argument, m_typed) || LacksTypedText(original.second_argument, m_typed))
    {
        return Report(Say("Nothing was typed, and \"%1\" needs it.", item.text.empty() ? item.action : item.text));
    }
    item.first_argument = InsertTypedText(original.first_argument, m_typed);
    item.second_argument = InsertTypedText(original.second_argument, m_typed);
    switch (ParseMenuAction(item.action))
    {
    case ACTION_NONE:
        return RESULT_DONE;
    case ACTION_LAUNCH_XBE:
        return LaunchItem(item);
    case ACTION_COPY:
    case ACTION_MOVE:
    case ACTION_RENAME:
    case ACTION_DELETE:
    case ACTION_ZIP:
    case ACTION_UNPACK:
    case ACTION_FORMAT:
        return m_files.Run(item, in_batch);
    case ACTION_ASK_USER:
    case ACTION_MESSAGE_BOX:
        return ShowQuestion(item, in_batch);
    case ACTION_INPUT_BOX:
        return AskForText(item);
    default:
        return RunCommand(item);
    }
}

template <typename RunnableScreen> void ActionRunner::RunScreen(RunnableScreen &screen)
{
    m_screen.Show(&screen);
    screen.Run();
    m_screen.Show(&m_home);
}

template <typename RunnableScreen> void ActionRunner::RunScreenWithSound(RunnableScreen &screen)
{
    const MusicPause quiet(m_music);
    RunScreen(screen);
}

void ActionRunner::OpenMusicPlayer(const std::string &path)
{
    m_screen.Show(&m_music_screen);
    m_music_screen.Run(path);
    m_screen.Show(&m_home);
}

void ActionRunner::PlayVideos(const std::string &path)
{
    FileQuestion question = {"Video player", VIDEO_EXTENSIONS, ""};
    std::string video = path;
    while (!video.empty() || m_file_picker.Run(question, video))
    {
        m_screen.Show(&m_videos);
        m_videos.Run(std::vector<std::string>(1, video), 0);
        m_screen.Show(&m_home);
        if (!path.empty())
        {
            return;
        }
        // Back in the list at the one that was shown
        question.start = video;
        video.erase();
    }
}

ActionResult ActionRunner::RunCommand(const MenuEntry &item)
{
    switch (ParseMenuAction(item.action))
    {
    case ACTION_LAUNCH_DVD:
        return OpenDisc();
    case ACTION_FILE_MANAGER:
        OpenFileManager(item.first_argument.empty() ? "" : m_files.ResolvePath(item.first_argument));
        return RESULT_DONE;
    case ACTION_TEXT_EDITOR:
        return OpenTextEditor(item.first_argument.empty() ? "" : m_files.ResolvePath(item.first_argument));
    case ACTION_SAVED_GAMES:
        OpenSavedGames("");
        return RESULT_DONE;
    case ACTION_MUSIC_PLAYER:
        OpenMusicPlayer(item.first_argument.empty() ? "" : m_files.ResolvePath(item.first_argument));
        return RESULT_DONE;
    case ACTION_VIDEO_PLAYER:
        PlayVideos(item.first_argument.empty() ? "" : m_files.ResolvePath(item.first_argument));
        return RESULT_DONE;
    case ACTION_SOUNDTRACKS:
        RunScreenWithSound(m_soundtracks);
        return RESULT_DONE;
    case ACTION_LIVE_ACCOUNTS:
        RunScreen(m_live_accounts);
        return RESULT_DONE;
    case ACTION_FTP_CLIENT:
        m_servers.Run();
        return RESULT_DONE;
    case ACTION_SETTINGS:
        OpenSettings(false);
        return RESULT_DONE;
    case ACTION_THEMES:
        OpenSettings(true);
        return RESULT_DONE;
    case ACTION_SET_CLOCK:
        m_settings.SetTime();
        return RESULT_DONE;
    case ACTION_SYSTEM_INFO:
        RunScreen(m_system_info);
        return RESULT_DONE;
    default:
        return RunSetupCommand(item);
    }
}

ActionResult ActionRunner::RunSetupCommand(const MenuEntry &item)
{
    switch (ParseMenuAction(item.action))
    {
    case ACTION_VIDEO_MODE:
        return ChangeVideoMode(item);
    case ACTION_PARTITIONS:
        RunScreen(m_partitions);
        // One with games may have been formatted
        m_library.Forget();
        return RESULT_DONE;
    case ACTION_PREPARE_DISK:
        return HardDiskSetup(m_dialogs, m_drives, m_formatter).Run();
    case ACTION_XENIUM_OS:
        m_launcher.StartXeniumOs();
        return RESULT_DONE;
    case ACTION_X2_IGR_ON:
        return SwitchX2Igr(true);
    case ACTION_X2_IGR_OFF:
        return SwitchX2Igr(false);
    default:
        return RunConsoleCommand(item);
    }
}

ActionResult ActionRunner::RunConsoleCommand(const MenuEntry &item)
{
    switch (ParseMenuAction(item.action))
    {
    case ACTION_REBOOT:
        m_launcher.Reboot();
        return RESULT_DONE;
    case ACTION_RESET:
        m_launcher.StartDefaultDashboard();
        return RESULT_DONE;
    case ACTION_POWER_CYCLE:
        m_launcher.PowerCycle();
        return RESULT_DONE;
    case ACTION_SHUTDOWN:
        m_launcher.ShutDown();
        return RESULT_DONE;
    case ACTION_NET_RESET:
        m_network.UseSavedAddress();
        return RESULT_DONE;
    case ACTION_FTP_START:
        m_network.SetFtpWanted(true);
        return RESULT_DONE;
    case ACTION_FTP_STOP:
        m_network.SetFtpWanted(false);
        return RESULT_DONE;
    case ACTION_FTP_RESET:
        m_network.StopFtpForNow();
        m_network.SetFtpWanted(true);
        return RESULT_DONE;
    case ACTION_TRAY_OPEN:
        OpenTray();
        return RESULT_DONE;
    case ACTION_TRAY_CLOSE:
        CloseTray();
        return RESULT_DONE;
    default:
        return Report(Say("\"%1\" isn't something this dashboard can do.", item.action));
    }
}

// Programs only know backslashes
static std::string launch_argument(const std::string &argument)
{
    const std::string path = NormalizePath(argument);
    return IsAbsolutePath(path) ? path : argument;
}

ActionResult ActionRunner::LaunchItem(const MenuEntry &item, unsigned int game_regions)
{
    const std::string xbe = NormalizePath(item.action);
    const bool is_remembered = m_config.Config().Preferences().menu.has_recent && !item.is_protected;
    if (is_remembered && FileExists(xbe) && m_launcher.CanStart(xbe) && ToLower(xbe.substr(0, 2)) != "d:")
    {
        m_recent.Add(item);
    }
    LaunchOptions options;
    options.game_regions = (game_regions != 0) ? game_regions : GameRegionOf(item.tv_standard);
    options.argument = launch_argument(item.first_argument);
    return Report(m_launcher.Launch(xbe, options));
}

void ActionRunner::LaunchInTvMode(const MenuEntry &item)
{
    static const LPCWSTR labels[] = {L"NTSC", L"PAL"};
    static const bool enabled[] = {true, true};
    static const unsigned int regions[] = {XC_GAME_REGION_NA | XC_GAME_REGION_JAPAN, XC_GAME_REGION_RESTOFWORLD};
    const MenuRequest menu = {L"Start in this TV mode", labels, enabled, 2, 0, MENU_FOOTER_SUBMENU, NULL};
    const int mode = m_menus.Run(menu);
    if (mode >= 0 && Unlock(item))
    {
        LaunchItem(item, regions[mode]);
    }
}

ActionResult ActionRunner::ShowQuestion(const MenuEntry &item, bool in_batch)
{
    // A new line is written as those two characters
    const std::string message = ReplaceAll(item.text.empty() ? item.second_argument : item.text, "\\n", "\n");
    if (ParseMenuAction(item.action) == ACTION_MESSAGE_BOX)
    {
        m_dialogs.Tell(item.first_argument, message);
        return RESULT_DONE;
    }
    const bool agreed = m_dialogs.Ask(item.first_argument, message, "Yes");
    return (agreed || !in_batch) ? RESULT_DONE : RESULT_DECLINED;
}

ActionResult ActionRunner::AskForText(const MenuEntry &item)
{
    const std::string start = item.text.empty() ? item.second_argument : item.text;
    const KeyboardRequest request = {item.first_argument, start.substr(0, TYPED_TEXT_MAX), TYPED_TEXT_MAX, false};
    std::string typed;
    if (!m_keyboard.Run(request, typed))
    {
        return RESULT_DECLINED;
    }
    m_typed = Trim(typed);
    return RESULT_DONE;
}

ActionResult ActionRunner::OpenTextEditor(const std::string &path)
{
    if (path.empty())
    {
        m_editor.OpenNew("E:\\");
    }
    else if (!m_editor.Open(path))
    {
        return RESULT_FAILED;
    }
    RunScreen(m_editor);
    return RESULT_DONE;
}

ActionResult ActionRunner::ChangeVideoMode(const MenuEntry &item)
{
    TvMode mode;
    if (!ParseTvMode(item.first_argument, item.second_argument, mode))
    {
        return Report(Say("\"%1\" isn't a video mode. There are NTSC M, NTSC J, PAL50 and PAL60.", item.first_argument));
    }
    const ConsoleVideo old = ReadConsoleVideo();
    ConsoleVideo video = old;
    video.standard = mode.standard;
    if (mode.standard == STANDARD_PAL)
    {
        video.flags = mode.is_60hz ? (old.flags | XC_VIDEO_FLAGS_PAL_60Hz) : (old.flags & ~XC_VIDEO_FLAGS_PAL_60Hz);
    }
    return (video == old) ? RESULT_DONE : TryVideo(video);
}

ActionResult ActionRunner::SwitchX2Igr(bool on)
{
    if (IsX2IgrOn() == on)
    {
        return RESULT_DONE;
    }
    if (!SetX2Igr(on))
    {
        return Report(Say("The in-game reset can't be changed: %1", DescribeFileError(GetLastError())));
    }
    m_launcher.Reboot();
    return RESULT_DONE;
}

void ActionRunner::OpenSettings(bool only_themes)
{
    const EepromCopy eeprom = {ReadConsoleIdentity(), ReadConsoleVideo(), ReadConsoleAudio(), "", false};
    const SettingsCopy old = {m_config.Config().Ftp(), m_config.Config().Preferences(), eeprom, LoadNetSettings()};
    SettingsCopy settings = old;
    if (only_themes)
    {
        m_settings.RunThemes(settings.preferences);
    }
    else
    {
        m_settings.Run(settings);
    }
    Save(settings.ftp, settings.preferences);
    if (!(settings.network == old.network))
    {
        UseNetwork(settings.network);
    }
    UseEeprom(settings.eeprom, old.eeprom);
}

// Does nothing if they are the same
void ActionRunner::Save(const FtpSettings &ftp, const DashPreferences &preferences)
{
    const FtpSettings old_ftp = m_config.Config().Ftp();
    const DashPreferences old_preferences = m_config.Config().Preferences();
    if (ftp == old_ftp && preferences == old_preferences)
    {
        return;
    }
    m_config.Config().SetFtp(ftp);
    m_config.Config().SetPreferences(preferences);
    m_settings_user.ApplySettings(old_ftp, old_preferences);
    std::string problem;
    if (!m_config.Save(problem))
    {
        m_dialogs.TellError(problem);
    }
}

void ActionRunner::UseNetwork(const NetSettings &network)
{
    if (!SaveNetSettings(network))
    {
        m_dialogs.TellError("The network settings can't be saved.");
        return;
    }
    m_network.UseSavedAddress();
}

void ActionRunner::UseEeprom(const EepromCopy &eeprom, const EepromCopy &old)
{
    if (eeprom.wants_reset || !eeprom.backup.empty())
    {
        RebootAfter(eeprom.wants_reset ? ResetOwnerSettings() : RestoreEeprom(eeprom.backup));
        return;
    }
    if (eeprom.audio_flags != old.audio_flags && !SaveConsoleAudio(eeprom.audio_flags))
    {
        m_dialogs.TellError("The sound settings can't be saved.");
    }
    const bool is_changed = !(eeprom.identity == old.identity) && ChangeIdentity(eeprom.identity, old.identity);
    if (!(eeprom.video == old.video))
    {
        TryVideo(eeprom.video);
    }
    if (is_changed && m_dialogs.Ask("EEPROM", "The changes are saved. The console uses them once it's restarted.", "Restart"))
    {
        m_launcher.Reboot();
    }
}

void ActionRunner::RebootAfter(const std::string &problem)
{
    if (!problem.empty())
    {
        m_dialogs.TellError(problem);
        return;
    }
    m_launcher.Reboot();
}

static std::string describe_changes(const ConsoleIdentity &identity, const ConsoleIdentity &old)
{
    struct Change
    {
        bool is_changed;
        const char *warning;
    };
    const bool has_other_disk_key = identity.hard_disk_key != old.hard_disk_key;
    const Change changes[] = {{identity.serial_number != old.serial_number, "The serial number changes."},
                              {identity.mac_address != old.mac_address, "The MAC address changes."},
                              {identity.online_key != old.online_key, "The online key changes: Xbox Live and services like it won't know the console."},
                              {identity.game_region != old.game_region, "The game region changes."}};
    std::string text;
    for (int i = 0; i < (int)ArrayLength(changes); i++)
    {
        text += changes[i].is_changed ? std::string(Translated(changes[i].warning)) + " " : "";
    }
    return has_other_disk_key ? text + DiskKeyWarning() + " " : text;
}

bool ActionRunner::ChangeIdentity(const ConsoleIdentity &identity, const ConsoleIdentity &old)
{
    const std::string question = describe_changes(identity, old) + Translated("The EEPROM is backed up first. Don't turn the console off meanwhile.");
    if (!m_dialogs.Ask("Change the EEPROM?", question, "Change"))
    {
        return false;
    }
    const std::string problem = SaveConsoleIdentity(identity);
    if (!problem.empty())
    {
        m_dialogs.TellError(problem);
    }
    return problem.empty();
}

ActionResult ActionRunner::TryVideo(const ConsoleVideo &video)
{
    static const char QUESTION[] = "The dashboard restarts to show the new video settings, and asks if the picture is right. If you can't see it, wait: the "
                                   "old settings come back by themselves.";
    if (!m_dialogs.Ask("Video settings", QUESTION, "Restart"))
    {
        return RESULT_DECLINED;
    }
    if (!StartVideoTrial(video))
    {
        FinishVideoTrial(false);
        return Report(Translated("The video settings can't be saved."));
    }
    return Report(m_launcher.Restart());
}

void ActionRunner::AssignShortcut(const MenuEntry &entry)
{
    DashPreferences preferences = m_config.Config().Preferences();
    if (m_settings.AssignShortcut(entry.action, preferences))
    {
        Save(m_config.Config().Ftp(), preferences);
        m_dialogs.Tell("Button shortcut", Say("Hold the button while the dashboard starts to open %1.", entry.text));
    }
}

void ActionRunner::UseForDiscs(const MenuEntry &entry)
{
    static const DiscKind kinds[] = {DISC_VIDEO, DISC_AUDIO, DISC_DATA};
    SettingLabels labels;
    for (int i = 0; i < (int)ArrayLength(kinds); i++)
    {
        labels.Add(DescribeDiscs(kinds[i]));
    }
    const int chosen = labels.Run(m_menus, L"Open these with it", 0, MENU_FOOTER_SUBMENU);
    if (chosen < 0)
    {
        return;
    }
    DashPreferences preferences = m_config.Config().Preferences();
    preferences.discs.kinds[kinds[chosen]].program = NormalizePath(entry.action);
    Save(m_config.Config().Ftp(), preferences);
    m_dialogs.Tell(DescribeDiscs(kinds[chosen]), Say("%1 opens them from now on.", entry.text));
}

void ActionRunner::RunShortcut(const std::string &action)
{
    MenuEntry item;
    item.text = DescribeMenuAction(action);
    item.action = action;
    RunItem(item, false);
}

// Discs

ActionResult ActionRunner::OpenDisc()
{
    if (!m_drives.IsMounted('D'))
    {
        return Report(Translated("There is no DVD drive."));
    }
    if (ReadTrayState() != TRAY_HAS_DISC)
    {
        return Report(Translated("There is no disc in the drive."));
    }
    m_drives.RemountDvd();
    DiscCheck check;
    m_dialogs.RunProgress(check, "Reading the disc");
    return check.IsCancelled() ? RESULT_FAILED : OpenDiscOf(check.Kind());
}

void ActionRunner::OpenInsertedDisc()
{
    const DiscPreferences discs = m_config.Config().Preferences().discs;
    bool any_wanted = false;
    for (int i = 0; i < DISC_KIND_COUNT; i++)
    {
        any_wanted = any_wanted || discs.kinds[i].auto_start;
    }
    if (!any_wanted || !m_drives.IsMounted('D') || m_drives.RunsFromDvd())
    {
        return;
    }
    DiscCheck check;
    m_dialogs.RunProgress(check, "Reading the disc");
    const bool wanted = check.Kind() != DISC_UNKNOWN && discs.kinds[check.Kind()].auto_start;
    if (wanted && !check.IsCancelled())
    {
        OpenDiscOf(check.Kind());
    }
}

ActionResult ActionRunner::OpenDiscOf(DiscKind kind)
{
    const std::string program = (kind == DISC_UNKNOWN) ? "" : m_config.Config().Preferences().discs.kinds[kind].program;
    if (kind != DISC_GAME && !program.empty())
    {
        return Report(m_launcher.Launch(program));
    }
    switch (kind)
    {
    case DISC_GAME:
        return Report(m_launcher.Launch("D:\\default.xbe"));
    case DISC_VIDEO:
        return Report(Translated(
            "This is a video DVD, and no program is chosen for them. To choose one, select it in the menu, press START and choose \"Open discs with it\"."));
    case DISC_DATA:
        OpenFileManager("D:\\");
        return RESULT_DONE;
    case DISC_AUDIO:
        RunScreenWithSound(m_audio_cd);
        return RESULT_DONE;
    default:
        return Report(Translated("The disc can't be read."));
    }
}

// What was left open there comes back
void ActionRunner::OpenFileManager(const std::string &folder)
{
    m_screen.Show(&m_file_manager);
    const std::string xbe = m_file_manager.Run(folder);
    m_screen.Show(&m_home);
    if (!xbe.empty())
    {
        Report(m_launcher.Launch(xbe));
    }
}

void ActionRunner::OpenSavedGames(const std::string &title_id)
{
    m_screen.Show(&m_saves);
    m_saves.Run(title_id);
    m_screen.Show(&m_home);
}

void ActionRunner::ShowInformation(const MenuEntry &entry)
{
    XbeInfo info;
    const std::string xbe = NormalizePath(entry.action);
    if (entry.is_list || ParseMenuAction(entry.action) != ACTION_LAUNCH_XBE)
    {
        return;
    }
    if (!ReadXbeInfo(xbe, info))
    {
        m_dialogs.TellError(Say("%1 can't be read.", ShownPath(xbe)));
        return;
    }
    m_dialogs.Tell(
        entry.text,
        Say("Title: %1\nTitle ID: %2\nRegion: %3\n%4", info.title, FormatText("%08X", info.title_id), DescribeXbeRegion(info.region), ShownPath(xbe)));
}

enum ContextItem
{
    CONTEXT_OPEN,
    CONTEXT_TV_MODE,
    CONTEXT_INFORMATION,
    CONTEXT_FOLDER,
    CONTEXT_SAVES,
    CONTEXT_MEDIA,
    CONTEXT_DELETE,
    CONTEXT_SHORTCUT,
    CONTEXT_DISCS,
    CONTEXT_EDIT,
    CONTEXT_REFRESH
};

// Only the action is kept, so it has to be all of the item
static bool can_be_shortcut(const MenuEntry &entry)
{
    const bool is_plain = entry.first_argument.empty() && entry.second_argument.empty() && entry.tv_standard == STANDARD_UNKNOWN;
    return !entry.is_list && is_plain && ParseMenuAction(entry.action) != ACTION_NONE;
}

// A menu some of whose items aren't there
class ContextChoices
{
  public:
    void Add(ContextItem item, const char *label, bool enabled)
    {
        m_items.push_back(item);
        m_labels.Add(label, enabled);
    }
    // Below 0 if none was chosen
    int Run(MenuRunner &menus, const std::string &title) const
    {
        const int chosen = m_labels.Run(menus, Widen(title).c_str(), 0, MENU_FOOTER_TOP_LEVEL);
        return (chosen < 0) ? chosen : m_items[chosen];
    }

  private:
    SettingLabels m_labels;
    std::vector<ContextItem> m_items;
};

void ActionRunner::ShowContextMenu(const MenuEntry *entry)
{
    const MenuOptions options = m_config.Config().Preferences().menu;
    XbeInfo info;
    const bool is_xbe = entry != NULL && !entry->is_list && ParseMenuAction(entry->action) == ACTION_LAUNCH_XBE;
    const std::string xbe = is_xbe ? NormalizePath(entry->action) : "";
    const bool readable = is_xbe && ReadXbeInfo(xbe, info);
    const std::string title_id = readable ? FormatText("%08x", info.title_id) : "";
    const std::string game = is_xbe ? DeletableGameFolder(m_config.Config().Menu(), xbe, m_drives.DisplayPath(HOME_FOLDER)) : "";
    const bool is_open = entry != NULL && !entry->is_protected;

    ContextChoices choices;
    choices.Add(CONTEXT_OPEN, "Open", entry != NULL);
    choices.Add(CONTEXT_TV_MODE, "Start in NTSC or PAL...", readable);
    choices.Add(CONTEXT_INFORMATION, "Information", readable);
    choices.Add(CONTEXT_FOLDER, "Open its folder", is_xbe);
    choices.Add(CONTEXT_SAVES, "Open its saved games", readable && FolderExists("E:\\UDATA\\" + title_id));
    if (!options.media_server.empty())
    {
        choices.Add(CONTEXT_MEDIA, "Download its picture and video", readable);
    }
    if (options.can_delete)
    {
        choices.Add(CONTEXT_DELETE, "Delete the game...", !game.empty());
    }
    choices.Add(CONTEXT_SHORTCUT, "Start with a button...", is_open && can_be_shortcut(*entry));
    choices.Add(CONTEXT_DISCS, "Open discs with it...", is_open && readable);
    if (options.can_edit)
    {
        choices.Add(CONTEXT_EDIT, "Edit the menu...", m_menu_editor.CanEdit());
    }
    choices.Add(CONTEXT_REFRESH, "Read the game lists again", true);

    switch (choices.Run(m_menus, entry != NULL ? entry->text : Translated("Menu")))
    {
    case CONTEXT_OPEN:
        Select(*entry);
        break;
    case CONTEXT_TV_MODE:
        LaunchInTvMode(*entry);
        break;
    case CONTEXT_INFORMATION:
        ShowInformation(*entry);
        break;
    case CONTEXT_FOLDER:
        OpenFileManager(ParentPath(xbe));
        break;
    case CONTEXT_SAVES:
        OpenSavedGames(title_id);
        break;
    case CONTEXT_MEDIA:
        DownloadMedia(GameMediaRequest{options.media_server, info.title_id, ParentPath(xbe)});
        break;
    case CONTEXT_DELETE:
        DeleteGame(*entry, game);
        break;
    case CONTEXT_SHORTCUT:
        AssignShortcut(*entry);
        break;
    case CONTEXT_DISCS:
        UseForDiscs(*entry);
        break;
    case CONTEXT_EDIT:
        EditMenu(entry);
        break;
    case CONTEXT_REFRESH:
        RefreshGames();
        break;
    default:
        break;
    }
}

void ActionRunner::EditMenu(const MenuEntry *entry)
{
    if (entry == NULL || Unlock(*entry))
    {
        m_menu_editor.Run(entry);
    }
}

void ActionRunner::DownloadMedia(const GameMediaRequest &request)
{
    m_home.ForgetDetails(); // Its video can be the one that is replaced
    DownloadGameMedia(m_dialogs, request);
    m_home.ForgetDetails();
}

void ActionRunner::DeleteGame(const MenuEntry &entry, const std::string &folder)
{
    if (Unlock(entry) &&
        m_dialogs.Ask("Delete the game", Say("Delete %1 and everything in %2? This can't be undone. Its saved games stay.", entry.text, folder), "Delete"))
    {
        m_files.Delete(folder);
        if (entry.in_config && !FileExists(NormalizePath(entry.action)))
        {
            m_menu_editor.Drop(entry);
        }
        m_recent.ForgetDeleted(folder);
        const MenuEntry recent = RecentList();
        if (m_home.OpenList().text == recent.text)
        {
            m_home.Refill(m_home.LevelCount() - 1, recent, recent.entries);
            m_library.Forget();
            return;
        }
        RefreshGames();
    }
}
