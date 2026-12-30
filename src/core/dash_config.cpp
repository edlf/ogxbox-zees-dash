#include "dash_config.h"
#include "config_text.h"
#include "default_config.h"
#include "name_choice.h"
#include "path_utils.h"
#include "text_utils.h"
#include <algorithm>

static const int MAX_FTP_USERS = 15;
static const int NTP_PORT = 123;

static const char *const g_PreviewModeNames[PREVIEW_MODE_COUNT] = {"sound", "silent", "off"};

const char *PreviewModeName(PreviewMode mode)
{
    return g_PreviewModeNames[mode];
}

static PreviewMode parse_preview_mode(const std::string &name)
{
    return (PreviewMode)FindName(g_PreviewModeNames, PREVIEW_MODE_COUNT, name);
}

static const char *const g_StartMusicNames[START_MUSIC_COUNT] = {"off", "folder", "soundtracks"};

const char *StartMusicName(StartMusic music)
{
    return g_StartMusicNames[music];
}

static StartMusic parse_start_music(const std::string &name)
{
    return (StartMusic)FindName(g_StartMusicNames, START_MUSIC_COUNT, name);
}

static RepeatMode parse_repeat_mode(const std::string &name)
{
    for (int i = 0; i < REPEAT_MODE_COUNT; i++)
    {
        if (EqualsIgnoreCase(Trim(name), RepeatModeName((RepeatMode)i)))
        {
            return (RepeatMode)i;
        }
    }
    return REPEAT_ALL;
}

const char *ShortcutButtonName(int button)
{
    static const char *const names[SHORTCUT_COUNT] = {"A",
                                                      "B",
                                                      "X",
                                                      "Y",
                                                      "Black",
                                                      "White",
                                                      "Start",
                                                      "Remote 1",
                                                      "Remote 2",
                                                      "Remote 3",
                                                      "Remote 4",
                                                      "Remote 5",
                                                      "Remote 6",
                                                      "Remote 7",
                                                      "Remote 8",
                                                      "Remote 9",
                                                      "Remote 0"};
    return names[button];
}

int ShortcutOfDigit(int digit)
{
    return (digit == 0) ? SHORTCUT_REMOTE_0 : SHORTCUT_REMOTE_1 + digit - 1;
}

static const char *const g_TextSizeNames[TEXT_SIZE_COUNT] = {"normal", "large"};

const char *TextSizeName(TextSize size)
{
    return g_TextSizeNames[size];
}

DashConfig::DashConfig()
{
    ParseError error;
    Parse(DEFAULT_CONFIG, error);
}

static JsonValue default_menu()
{
    JsonValue document;
    ParseError error;
    ParseJson(DEFAULT_CONFIG, document, error);
    return document.Get("menu");
}

bool DashConfig::Parse(const std::string &text, ParseError &error)
{
    JsonValue document;
    if (!ParseJson(text, document, error))
    {
        return false;
    }
    if (document.IsObject() && !document.Has("menu"))
    {
        document.Set("menu", default_menu());
    }
    if (!document.Get("menu").IsArray())
    {
        error.line = 1;
        error.message = "there is no \"menu\": [...]";
        return false;
    }
    m_document = document;
    ReadMenu();
    m_lock.password = ReadConfigText(document, "startupPassword");
    m_lock.max_tries = document.Get("startupPasswordTries").AsInt(3, 1, 100);
    ReadFtp(document.Get("ftp"));
    ReadPreferences(document);
    m_servers = ReadRemoteServers(document);
    return true;
}

void DashConfig::ReadMenu()
{
    m_menu = ReadMenuEntries(m_document.Get("menu"));
}

void DashConfig::ChangeEntry(const MenuEntry &entry)
{
    WriteMenuEntry(entry, FindMenuNode(m_document.ArrayAt("menu"), entry.place));
    ReadMenu();
}

std::vector<int> DashConfig::AddEntry(const MenuEntry &list, const MenuEntry &entry)
{
    JsonValue &items = ItemsOfMenuList(m_document.ArrayAt("menu"), list.place);
    JsonValue node = JsonValue::Object();
    WriteMenuEntry(entry, node);
    items.Add(node);
    std::vector<int> place = list.place;
    place.push_back((int)items.Values().size() - 1);
    ReadMenu();
    return place;
}

void DashConfig::RemoveEntry(const MenuEntry &entry)
{
    const std::vector<int> list(entry.place.begin(), entry.place.end() - 1);
    ItemsOfMenuList(m_document.ArrayAt("menu"), list).RemoveAt(entry.place.back());
    ReadMenu();
}

void DashConfig::MoveEntry(const MenuEntry &entry, int steps)
{
    const std::vector<int> list(entry.place.begin(), entry.place.end() - 1);
    JsonValue &items = ItemsOfMenuList(m_document.ArrayAt("menu"), list);
    const JsonValue node = items.At(entry.place.back());
    items.RemoveAt(entry.place.back());
    items.Insert(entry.place.back() + steps, node);
    ReadMenu();
}

void DashConfig::ReadFtp(const JsonValue &ftp)
{
    m_ftp.enabled = ftp.Get("enabled").AsBool(true);
    m_ftp.user = ReadConfigText(ftp, "user", "xbox");
    m_ftp.password = ReadConfigText(ftp, "password", "xbox");
    m_ftp.port = ftp.Get("port").AsInt(21, 1, 65535);
    m_ftp.max_users = ftp.Get("maxUsers").AsInt(4, 1, MAX_FTP_USERS);
    m_ftp.allow_boost = ftp.Get("boost").AsBool(true);
    m_ftp.is_discoverable = ftp.Get("discoverable").AsBool(false);
    m_ftp.fixes_names = ftp.Get("autoRename").AsBool(true);
    m_ftp.greeting = ReadConfigText(ftp, "greeting", "Welcome");
    m_ftp.system = ReadConfigText(ftp, "system", "");
    m_ftp.first_passive_port = ftp.Get("firstPassivePort").AsInt(1024, 1024, 65535);
    m_ftp.last_passive_port = ftp.Get("lastPassivePort").AsInt(65535, m_ftp.first_passive_port, 65535);
}

void DashConfig::ReadPreferences(const JsonValue &document)
{
    m_preferences.language = ReadConfigText(document, "language", AUTOMATIC_LANGUAGE);
    m_preferences.theme = ReadConfigText(document, "theme");
    m_preferences.text_size = (TextSize)FindName(g_TextSizeNames, TEXT_SIZE_COUNT, ReadConfigText(document, "textSize"));
    const JsonValue &picture = document.Get("picture");
    m_preferences.picture.flicker_filter = picture.Get("flickerFilter").AsInt(FLICKER_FILTER_MAX, 0, FLICKER_FILTER_MAX);
    m_preferences.picture.is_soft = picture.Get("soft").AsBool(false);
    m_preferences.animations = document.Get("animations").AsBool(true);
    m_preferences.previews = parse_preview_mode(ReadConfigText(document, "previewVideos"));
    m_preferences.drive_f = document.Get("driveF").AsBool(true);
    m_preferences.drive_g = document.Get("driveG").AsBool(true);
    m_preferences.discs = ReadDiscPreferences(document);
    m_preferences.shows_fahrenheit = document.Get("fahrenheit").AsBool(false);
    const JsonValue &menu = document.Get("menuOptions");
    m_preferences.menu.can_delete = menu.Get("delete").AsBool(true);
    m_preferences.menu.can_edit = menu.Get("edit").AsBool(false);
    m_preferences.menu.media_server = Trim(ReadConfigText(menu, "mediaServer"));
    m_preferences.menu.has_recent = menu.Get("recent").AsBool(true);
    m_preferences.saver = ReadSaverSettings(document);
    m_preferences.shutdown_minutes = document.Get("shutdownMinutes").AsInt(0, 0, 600);
    m_preferences.light = ReadLightSettings(document);
    m_preferences.screen.x = document.Get("screenX").AsInt(0, -SCREEN_OFFSET_MAX, SCREEN_OFFSET_MAX);
    m_preferences.screen.y = document.Get("screenY").AsInt(0, -SCREEN_OFFSET_MAX, SCREEN_OFFSET_MAX);
    m_preferences.screen.width = document.Get("screenWidth").AsInt(SCREEN_SIZE_FULL, SCREEN_SIZE_MIN, SCREEN_SIZE_FULL);
    m_preferences.screen.height = document.Get("screenHeight").AsInt(SCREEN_SIZE_FULL, SCREEN_SIZE_MIN, SCREEN_SIZE_FULL);
    const JsonValue &shortcuts = document.Get("shortcuts");
    for (int i = 0; i < SHORTCUT_COUNT; i++)
    {
        m_preferences.shortcuts[i] = Trim(ReadConfigText(shortcuts, ShortcutButtonName(i)));
    }

    const JsonValue &clock = document.Get("clock");
    m_preferences.sync_clock = clock.Get("sync").AsBool(true);
    m_preferences.time_server = Trim(ReadConfigText(clock, "server", "pool.ntp.org"));
    m_preferences.time_port = clock.Get("port").AsInt(NTP_PORT, 1, 65535);

    const JsonValue &music = document.Get("music");
    m_preferences.music.folder = NormalizePath(ReadConfigText(music, "folder", "E:/Music"));
    m_preferences.music.shuffle = music.Get("shuffle").AsBool(false);
    m_preferences.music.repeat = parse_repeat_mode(ReadConfigText(music, "repeat"));
    m_preferences.music.at_start = parse_start_music(ReadConfigText(music, "atStart"));

    const JsonValue &volume = document.Get("volume");
    m_preferences.volume.music = volume.Get("music").AsInt(100, 0, 100);
    m_preferences.volume.menu = volume.Get("menu").AsInt(50, 0, 100);
}

bool operator==(const FtpSettings &a, const FtpSettings &b)
{
    return a.enabled == b.enabled && a.user == b.user && a.password == b.password && a.port == b.port && a.max_users == b.max_users &&
           a.allow_boost == b.allow_boost && a.is_discoverable == b.is_discoverable && a.fixes_names == b.fixes_names && a.greeting == b.greeting &&
           a.system == b.system && a.first_passive_port == b.first_passive_port && a.last_passive_port == b.last_passive_port;
}

bool operator==(const MusicSettings &a, const MusicSettings &b)
{
    return a.folder == b.folder && a.shuffle == b.shuffle && a.repeat == b.repeat && a.at_start == b.at_start;
}

bool operator==(const VolumeSettings &a, const VolumeSettings &b)
{
    return a.music == b.music && a.menu == b.menu;
}

bool operator==(const MenuOptions &a, const MenuOptions &b)
{
    return a.can_delete == b.can_delete && a.can_edit == b.can_edit && a.has_recent == b.has_recent && a.media_server == b.media_server;
}

bool operator==(const PictureSettings &a, const PictureSettings &b)
{
    return a.flicker_filter == b.flicker_filter && a.is_soft == b.is_soft;
}

bool operator==(const DashPreferences &a, const DashPreferences &b)
{
    return a.language == b.language && a.theme == b.theme && a.picture == b.picture && a.text_size == b.text_size && a.animations == b.animations &&
           a.previews == b.previews && a.drive_f == b.drive_f && a.drive_g == b.drive_g && a.discs == b.discs && a.shows_fahrenheit == b.shows_fahrenheit &&
           a.menu == b.menu && a.saver == b.saver && a.shutdown_minutes == b.shutdown_minutes && a.light == b.light && a.screen == b.screen &&
           std::equal(a.shortcuts, a.shortcuts + SHORTCUT_COUNT, b.shortcuts) && a.sync_clock == b.sync_clock && a.time_server == b.time_server &&
           a.time_port == b.time_port && a.music == b.music && a.volume == b.volume;
}

void DashConfig::SetFtp(const FtpSettings &settings)
{
    m_ftp = settings;
    JsonValue &ftp = m_document.ObjectAt("ftp");
    ftp.Set("enabled", JsonValue::Bool(settings.enabled));
    ftp.Set("user", MakeConfigText(settings.user));
    ftp.Set("password", MakeConfigText(settings.password));
    ftp.Set("port", JsonValue::Number(settings.port));
    ftp.Set("boost", JsonValue::Bool(settings.allow_boost));
    ftp.Set("discoverable", JsonValue::Bool(settings.is_discoverable));
    ftp.Set("autoRename", JsonValue::Bool(settings.fixes_names));
}

void DashConfig::SetPreferences(const DashPreferences &preferences)
{
    m_preferences = preferences;
    m_document.Set("language", MakeConfigText(preferences.language));
    m_document.Set("theme", MakeConfigText(preferences.theme));
    m_document.Set("textSize", MakeConfigText(TextSizeName(preferences.text_size)));
    JsonValue &picture = m_document.ObjectAt("picture");
    picture.Set("flickerFilter", JsonValue::Number(preferences.picture.flicker_filter));
    picture.Set("soft", JsonValue::Bool(preferences.picture.is_soft));
    m_document.Set("animations", JsonValue::Bool(preferences.animations));
    m_document.Set("previewVideos", MakeConfigText(PreviewModeName(preferences.previews)));
    m_document.Set("driveF", JsonValue::Bool(preferences.drive_f));
    m_document.Set("driveG", JsonValue::Bool(preferences.drive_g));
    WriteDiscPreferences(preferences.discs, m_document);
    m_document.Set("shutdownMinutes", JsonValue::Number(preferences.shutdown_minutes));
    WriteLightSettings(preferences.light, m_document);
    m_document.Set("screenX", JsonValue::Number(preferences.screen.x));
    m_document.Set("screenY", JsonValue::Number(preferences.screen.y));
    m_document.Set("screenWidth", JsonValue::Number(preferences.screen.width));
    m_document.Set("screenHeight", JsonValue::Number(preferences.screen.height));
    m_document.Set("fahrenheit", JsonValue::Bool(preferences.shows_fahrenheit));
    JsonValue &menu = m_document.ObjectAt("menuOptions");
    menu.Set("delete", JsonValue::Bool(preferences.menu.can_delete));
    menu.Set("edit", JsonValue::Bool(preferences.menu.can_edit));
    menu.Set("recent", JsonValue::Bool(preferences.menu.has_recent));
    menu.Set("mediaServer", MakeConfigText(preferences.menu.media_server));
    WriteSaverSettings(preferences.saver, m_document);

    JsonValue &shortcuts = m_document.ObjectAt("shortcuts");
    for (int i = 0; i < SHORTCUT_COUNT; i++)
    {
        shortcuts.Set(ShortcutButtonName(i), MakeConfigText(preferences.shortcuts[i]));
    }

    JsonValue &clock = m_document.ObjectAt("clock");
    clock.Set("sync", JsonValue::Bool(preferences.sync_clock));
    clock.Set("server", MakeConfigText(preferences.time_server));
    clock.Set("port", JsonValue::Number(preferences.time_port));

    JsonValue &music = m_document.ObjectAt("music");
    music.Set("folder", MakeConfigText(ConfigPath(preferences.music.folder)));
    music.Set("shuffle", JsonValue::Bool(preferences.music.shuffle));
    music.Set("repeat", MakeConfigText(RepeatModeName(preferences.music.repeat)));
    music.Set("atStart", MakeConfigText(StartMusicName(preferences.music.at_start)));

    JsonValue &volume = m_document.ObjectAt("volume");
    volume.Set("music", JsonValue::Number(preferences.volume.music));
    volume.Set("menu", JsonValue::Number(preferences.volume.menu));
}

void DashConfig::SetServers(const std::vector<RemoteServer> &servers)
{
    m_servers = servers;
    WriteRemoteServers(servers, m_document);
}

std::string DashConfig::Format() const
{
    return WriteJson(m_document);
}
