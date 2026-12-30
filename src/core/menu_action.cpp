#include "menu_action.h"
#include "path_utils.h"
#include "text_utils.h"

struct ActionName
{
    const char *name;
    MenuAction action;
};

static const ActionName g_ActionNames[] = {
    {"LaunchDVD", ACTION_LAUNCH_DVD},
    {"FileManager", ACTION_FILE_MANAGER},
    {"FtpClient", ACTION_FTP_CLIENT},
    {"SavesManager", ACTION_SAVED_GAMES},
    {"GameManager", ACTION_SAVED_GAMES},
    {"MusicPlayer", ACTION_MUSIC_PLAYER},
    {"VideoPlayer", ACTION_VIDEO_PLAYER},
    {"Soundtracks", ACTION_SOUNDTRACKS},
    {"LiveAccounts", ACTION_LIVE_ACCOUNTS},
    {"Settings", ACTION_SETTINGS},
    {"Skins", ACTION_THEMES},
    {"Skin", ACTION_THEMES},
    {"SystemInfo", ACTION_SYSTEM_INFO},
    {"Partitions", ACTION_PARTITIONS},
    {"SetClock", ACTION_SET_CLOCK},
    {"Reboot", ACTION_REBOOT},
    {"Restart", ACTION_REBOOT},
    {"Reset", ACTION_RESET},
    {"PowerCycle", ACTION_POWER_CYCLE},
    {"Shutdown", ACTION_SHUTDOWN},
    {"FTPStart", ACTION_FTP_START},
    {"FTPStop", ACTION_FTP_STOP},
    {"FTPReset", ACTION_FTP_RESET},
    {"TrayOpen", ACTION_TRAY_OPEN},
    {"TrayClose", ACTION_TRAY_CLOSE},
    {"Copy", ACTION_COPY},
    {"Move", ACTION_MOVE},
    {"Rename", ACTION_RENAME},
    {"Delete", ACTION_DELETE},
    {"AskUser", ACTION_ASK_USER},
    {"MessageBox", ACTION_MESSAGE_BOX},
    {"InputBox", ACTION_INPUT_BOX},
    {"TextEditor", ACTION_TEXT_EDITOR},
    {"Format", ACTION_FORMAT},
    {"Zip", ACTION_ZIP},
    {"Unzip", ACTION_UNPACK},
    {"UnRar", ACTION_UNPACK},
    {"VideoMode", ACTION_VIDEO_MODE},
    {"NetReset", ACTION_NET_RESET},
    {"PrepareHD", ACTION_PREPARE_DISK},
    {"Xenium-OS", ACTION_XENIUM_OS},
    {"XeniumOS", ACTION_XENIUM_OS},
    {"X2IGR_ON", ACTION_X2_IGR_ON},
    {"X2IGR_OFF", ACTION_X2_IGR_OFF},
};

MenuAction ParseMenuAction(const std::string &action)
{
    const std::string name = Trim(action);
    if (name.empty())
    {
        return ACTION_NONE;
    }
    if (EndsWithIgnoreCase(name, ".xbe"))
    {
        return ACTION_LAUNCH_XBE;
    }
    for (size_t i = 0; i < sizeof(g_ActionNames) / sizeof(g_ActionNames[0]); i++)
    {
        if (EqualsIgnoreCase(name, g_ActionNames[i].name))
        {
            return g_ActionNames[i].action;
        }
    }
    return ACTION_UNSUPPORTED;
}

std::vector<OfferedAction> OfferedActions()
{
    static const OfferedAction actions[] = {
        {"LaunchDVD", "Launch DVD"},
        {"FileManager", "File manager"},
        {"FtpClient", "FTP client"},
        {"SavesManager", "Saved games"},
        {"MusicPlayer", "Music player"},
        {"VideoPlayer", "Video player"},
        {"Soundtracks", "Soundtracks"},
        {"LiveAccounts", "Xbox Live accounts"},
        {"TextEditor", "Text editor"},
        {"Settings", "Settings"},
        {"Skins", "Themes"},
        {"SystemInfo", "System information"},
        {"Partitions", "Hard disk partitions"},
        {"SetClock", "Set the clock"},
        {"TrayOpen", "Open the DVD tray"},
        {"TrayClose", "Close the DVD tray"},
        {"FTPStart", "Start the FTP server"},
        {"FTPStop", "Stop the FTP server"},
        {"FTPReset", "Restart the FTP server"},
        {"NetReset", "Restart the network"},
        {"Restart", "Reboot"},
        {"Reset", "Start the default dashboard"},
        {"PowerCycle", "Power cycle"},
        {"Shutdown", "Shut down"},
    };
    return std::vector<OfferedAction>(actions, actions + sizeof(actions) / sizeof(actions[0]));
}

std::string DescribeMenuAction(const std::string &action)
{
    static const size_t XBE_SUFFIX = 4;
    if (ParseMenuAction(action) != ACTION_LAUNCH_XBE)
    {
        return Trim(action);
    }
    const std::string path = NormalizePath(Trim(action));
    const std::string file = FileNameOf(path);
    const bool is_default = EqualsIgnoreCase(file, "default.xbe") && !IsDriveRoot(ParentPath(path));
    return is_default ? FileNameOf(ParentPath(path)) : file.substr(0, file.size() - XBE_SUFFIX);
}

std::string InsertTypedText(const std::string &argument, const std::string &typed)
{
    return EqualsIgnoreCase(Trim(argument), "KBResult") ? typed : ReplaceAll(argument, "$KBResult$", typed);
}

bool LacksTypedText(const std::string &argument, const std::string &typed)
{
    static const char MARK[] = "x";
    const bool has_name = typed.find_first_not_of(" ./\\") != std::string::npos;
    return !has_name && InsertTypedText(argument, "") != InsertTypedText(argument, MARK);
}
