#ifndef DASH_CONFIG_H_
#define DASH_CONFIG_H_

// Config.json: the menu and the settings. What the dashboard doesn't know in it
// is kept when settings are saved. No XDK headers.

#include "disc_settings.h"
#include "front_light.h"
#include "saver_settings.h"
#include "json_document.h"
#include "menu_entries.h"
#include "play_order.h"
#include "remote_servers.h"
#include "screen_map.h"
#include <string>

struct FtpSettings
{
    bool enabled;
    std::string user;
    std::string password;
    int port;
    int max_users;
    bool allow_boost; // Whole folders over one connection
    bool is_discoverable; // Other Xboxes that ask get the user and password
    bool fixes_names; // That the hard disk can't store
    std::string greeting;
    std::string system; // What SYST answers, empty for automatic
    int first_passive_port;
    int last_passive_port;
};

struct StartupLock
{
    std::string password; // Empty: no lock
    int max_tries;
};

// The buttons that can start something while the dashboard starts
enum ShortcutButton
{
    SHORTCUT_A,
    SHORTCUT_B,
    SHORTCUT_X,
    SHORTCUT_Y,
    SHORTCUT_BLACK,
    SHORTCUT_WHITE,
    SHORTCUT_START,
    SHORTCUT_HELD_COUNT, // Those above are for the start, those below for the home screen
    SHORTCUT_REMOTE_1 = SHORTCUT_HELD_COUNT,
    SHORTCUT_REMOTE_0 = SHORTCUT_REMOTE_1 + 9, // After the 9, as on the DVD remote
    SHORTCUT_COUNT
};
const char *ShortcutButtonName(int button);
// The one for a digit of the DVD remote
int ShortcutOfDigit(int digit);

// The videos of the menu's entries
enum PreviewMode
{
    PREVIEWS_WITH_SOUND,
    PREVIEWS_SILENT,
    PREVIEWS_OFF,
    PREVIEW_MODE_COUNT
};
// As in Config.json
const char *PreviewModeName(PreviewMode mode);

// The music that starts with the dashboard
enum StartMusic
{
    START_MUSIC_OFF,
    START_MUSIC_FOLDER,
    START_MUSIC_SOUNDTRACKS,
    START_MUSIC_COUNT
};
// As in Config.json
const char *StartMusicName(StartMusic music);

struct MusicSettings
{
    std::string folder; // Where the music player starts, and audio CDs are copied to
    bool shuffle;
    RepeatMode repeat;
    StartMusic at_start;
};

// In percent, 0 is silent
struct VolumeSettings
{
    int music; // Videos too
    int menu;
};

// What the home screen lets one do
struct MenuOptions
{
    bool can_delete; // Games
    bool can_edit;
    bool has_recent; // Otherwise they aren't remembered either
    std::string media_server; // The address of a folder with games' pictures and videos, empty for none
};

enum TextSize
{
    TEXT_NORMAL,
    TEXT_LARGE,
    TEXT_SIZE_COUNT
};
// As in Config.json and the settings
const char *TextSizeName(TextSize size);

// How the picture gets to the TV
struct PictureSettings
{
    int flicker_filter; // 0 to FLICKER_FILTER_MAX, for interlaced TV modes
    bool is_soft;
};
const int FLICKER_FILTER_MAX = 5;

const char AUTOMATIC_LANGUAGE[] = "automatic"; // The console's

struct DashPreferences
{
    std::string language; // AUTOMATIC_LANGUAGE or one of DashboardLanguages()
    std::string theme;
    PictureSettings picture;
    TextSize text_size;
    bool animations;
    PreviewMode previews;
    bool drive_f;
    bool drive_g;
    DiscPreferences discs;
    bool shows_fahrenheit;
    MenuOptions menu;
    SaverSettings saver;
    int shutdown_minutes;     // Without anyone using it, 0: never
    LightSettings light;
    ScreenPlacement screen;
    std::string shortcuts[SHORTCUT_COUNT]; // Actions, empty if none
    bool sync_clock;
    std::string time_server; // A name or an address
    int time_port;
    MusicSettings music;
    VolumeSettings volume;
};

bool operator==(const FtpSettings &a, const FtpSettings &b);
bool operator==(const MusicSettings &a, const MusicSettings &b);
bool operator==(const VolumeSettings &a, const VolumeSettings &b);
bool operator==(const MenuOptions &a, const MenuOptions &b);
bool operator==(const PictureSettings &a, const PictureSettings &b);
bool operator==(const DashPreferences &a, const DashPreferences &b);

class DashConfig
{
  public:
    // The defaults
    DashConfig();

    // False with the reason in error; the config is then unchanged
    bool Parse(const std::string &text, ParseError &error);
    std::string Format() const;

    const MenuEntry &Menu() const
    {
        return m_menu;
    }
    const FtpSettings &Ftp() const
    {
        return m_ftp;
    }
    const DashPreferences &Preferences() const
    {
        return m_preferences;
    }
    const StartupLock &Lock() const
    {
        return m_lock;
    }
    const std::vector<RemoteServer> &Servers() const
    {
        return m_servers;
    }
    // These change the document too, for Format()

    // Writes entry over the one with its place
    void ChangeEntry(const MenuEntry &entry);
    // At the end of a list, which has to be in the config. Returns its place.
    std::vector<int> AddEntry(const MenuEntry &list, const MenuEntry &entry);
    void RemoveEntry(const MenuEntry &entry);
    // Down by steps, up if it's negative. Only between the list's first and last.
    void MoveEntry(const MenuEntry &entry, int steps);
    void SetFtp(const FtpSettings &ftp);
    void SetPreferences(const DashPreferences &preferences);
    void SetServers(const std::vector<RemoteServer> &servers);

  private:
    void ReadMenu();
    void ReadFtp(const JsonValue &ftp);
    void ReadPreferences(const JsonValue &document);

    JsonValue m_document;
    MenuEntry m_menu;
    FtpSettings m_ftp;
    StartupLock m_lock;
    DashPreferences m_preferences;
    std::vector<RemoteServer> m_servers;
};

#endif // DASH_CONFIG_H_
