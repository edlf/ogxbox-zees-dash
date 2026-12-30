#include "clock_menu.h"
#include "console_clock.h"
#include "ntp_client.h"
#include "setting_labels.h"
#include "text_utils.h"
#include "translation.h"

static const size_t SERVER_NAME_MAX = 60;

enum ClockItem
{
    CLOCK_ITEM_TIME,
    CLOCK_ITEM_SYNC,
    CLOCK_ITEM_SERVER,
    CLOCK_ITEM_SYNC_NOW
};

ClockMenu::ClockMenu(const MenuParts &parts) : m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_keyboard(parts.keyboard), m_editor(parts.tools)
{
}

void ClockMenu::Configure(const Layout *layout)
{
    m_editor.Configure(layout);
}

bool ClockMenu::Run(DashPreferences &preferences)
{
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        labels.Add("Date and time...");
        labels.AddSwitch("Set by the time server at start", preferences.sync_clock);
        labels.Add(Say("Time server: %1", preferences.time_server));
        labels.Add("Set by the time server now");
        item = labels.Run(m_menus, L"Clock", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case CLOCK_ITEM_TIME:
            SetTime();
            break;
        case CLOCK_ITEM_SYNC:
            preferences.sync_clock = !preferences.sync_clock;
            break;
        case CLOCK_ITEM_SERVER:
            EditServer(preferences);
            break;
        case CLOCK_ITEM_SYNC_NOW:
            SetFromServer(preferences);
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE;
}

void ClockMenu::SetTime()
{
    ClockFields clock = ReadLocalClock();
    if (m_editor.Run(clock) && !SetLocalClock(clock))
    {
        m_dialogs.TellError("The clock can't be set.");
    }
}

void ClockMenu::EditServer(DashPreferences &preferences)
{
    const KeyboardRequest request = {"Time server", preferences.time_server, SERVER_NAME_MAX, false};
    std::string text;
    if (!m_keyboard.Run(request, text))
    {
        return;
    }
    const std::string server = Trim(text);
    if (server.empty() || server.find(' ') != std::string::npos)
    {
        m_dialogs.TellError("A time server is a name like pool.ntp.org, or an address like 192.168.0.1.");
        return;
    }
    preferences.time_server = server;
}

void ClockMenu::SetFromServer(const DashPreferences &preferences)
{
    ClockSyncTask task(preferences.time_server, preferences.time_port);
    m_dialogs.RunProgress(task, "Setting the clock");
    if (!task.Problem().empty())
    {
        m_dialogs.TellError(task.Problem());
    }
}
