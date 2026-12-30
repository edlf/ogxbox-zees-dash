#include "ftp_menu.h"
#include "setting_dialogs.h"
#include "setting_labels.h"
#include "text_utils.h"
#include "translation.h"

static const size_t LOGIN_TEXT_MAX = 31;

enum FtpItem
{
    FTP_ITEM_ENABLED,
    FTP_ITEM_USER,
    FTP_ITEM_PASSWORD,
    FTP_ITEM_PORT,
    FTP_ITEM_FIX_NAMES,
    FTP_ITEM_DISCOVERABLE,
    FTP_ITEM_BOOST
};

void FtpMenu::SwitchDiscoverable(FtpSettings &ftp)
{
    ftp.is_discoverable =
        !ftp.is_discoverable &&
        m_parts.tools.dialogs.Ask("Other Xboxes can find it", "Everybody on your network who asks gets the FTP user and password.", "Turn on");
}

bool FtpMenu::Run(FtpSettings &ftp)
{
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        labels.AddSwitch("FTP server", ftp.enabled);
        labels.Add(Say("User: %1", ftp.user));
        labels.Add("Password...");
        labels.Add(FormatText(Translated("Port: %d"), ftp.port));
        labels.AddSwitch("Change names the Xbox can't store", ftp.fixes_names);
        labels.AddSwitch("Other Xboxes can find it", ftp.is_discoverable);
        labels.AddSwitch("Boost uploads", ftp.allow_boost);
        item = labels.Run(m_parts.menus, L"FTP server", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case FTP_ITEM_ENABLED:
            ftp.enabled = !ftp.enabled;
            break;
        case FTP_ITEM_USER:
            AskRequiredText(m_parts, KeyboardRequest{"FTP user", ftp.user, LOGIN_TEXT_MAX, false}, ftp.user);
            break;
        case FTP_ITEM_PASSWORD:
            AskRequiredText(m_parts, KeyboardRequest{"FTP password", "", LOGIN_TEXT_MAX, true}, ftp.password);
            break;
        case FTP_ITEM_PORT:
            EditPort(ftp);
            break;
        case FTP_ITEM_FIX_NAMES:
            ftp.fixes_names = !ftp.fixes_names;
            break;
        case FTP_ITEM_DISCOVERABLE:
            SwitchDiscoverable(ftp);
            break;
        case FTP_ITEM_BOOST:
            ftp.allow_boost = !ftp.allow_boost;
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE;
}

void FtpMenu::EditPort(FtpSettings &ftp)
{
    const KeyboardRequest request = {"FTP port", FormatText("%d", ftp.port), 5, false};
    std::string text;
    if (!m_parts.keyboard.Run(request, text))
    {
        return;
    }
    const int port = ParseInt(text, 0, 1, 65535);
    if (port == 0)
    {
        m_parts.tools.dialogs.TellError("The port is a number from 1 to 65535.");
        return;
    }
    ftp.port = port;
}
