#ifndef MENU_ACTION_H_
#define MENU_ACTION_H_

// What an <Item>'s Action means. The names are UnleashX's, with
// FtpClient, MusicPlayer, VideoPlayer, Soundtracks, LiveAccounts and Partitions added. No XDK headers.

#include <string>
#include <vector>

enum MenuAction
{
    ACTION_NONE,        // No Action: a label
    ACTION_LAUNCH_XBE,  // The Action is the path
    ACTION_LAUNCH_DVD,
    ACTION_FILE_MANAGER,
    ACTION_FTP_CLIENT,
    ACTION_SAVED_GAMES,
    ACTION_MUSIC_PLAYER,
    ACTION_VIDEO_PLAYER,
    ACTION_SOUNDTRACKS,
    ACTION_LIVE_ACCOUNTS,
    ACTION_SETTINGS,
    ACTION_THEMES,      // UnleashX's Skins
    ACTION_SYSTEM_INFO,
    ACTION_PARTITIONS,
    ACTION_SET_CLOCK,
    ACTION_REBOOT,
    ACTION_RESET,       // Starts the default dashboard again
    ACTION_POWER_CYCLE,
    ACTION_SHUTDOWN,
    ACTION_FTP_START,
    ACTION_FTP_STOP,
    ACTION_FTP_RESET,
    ACTION_TRAY_OPEN,
    ACTION_TRAY_CLOSE,
    ACTION_COPY,
    ACTION_MOVE,
    ACTION_RENAME,
    ACTION_DELETE,
    ACTION_ASK_USER,
    ACTION_MESSAGE_BOX,
    ACTION_INPUT_BOX,
    ACTION_TEXT_EDITOR,
    ACTION_FORMAT,
    ACTION_ZIP,
    ACTION_UNPACK,      // Zips and rars
    ACTION_VIDEO_MODE,
    ACTION_NET_RESET,
    ACTION_PREPARE_DISK,
    ACTION_XENIUM_OS,
    ACTION_X2_IGR_ON,   // The X2 modchip's in-game reset
    ACTION_X2_IGR_OFF,
    ACTION_UNSUPPORTED  // UnleashX has it, this dashboard doesn't (or a typo)
};

MenuAction ParseMenuAction(const std::string &action);

struct OfferedAction
{
    const char *name; // As in Config.json
    const char *label;
};
// Those that need no arguments, to choose from
std::vector<OfferedAction> OfferedActions();
// Short, for a menu: "Halo" for "E:\Games\Halo\default.xbe"
std::string DescribeMenuAction(const std::string &action);
// An item's argument with what was typed last for "$KBResult$"
std::string InsertTypedText(const std::string &argument, const std::string &typed);
// An argument that needs it without anything to put there: "E:/Games/$KBResult$"
// would be the whole folder
bool LacksTypedText(const std::string &argument, const std::string &typed);

#endif // MENU_ACTION_H_
