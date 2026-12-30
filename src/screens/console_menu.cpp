#include "console_menu.h"
#include "array_length.h"
#include "console_name.h"
#include "setting_dialogs.h"
#include "setting_labels.h"
#include "translation.h"

static const int g_ShutdownChoices[] = {0, 15, 30, 60, 120, 240}; // Minutes

enum ConsoleItem
{
    CONSOLE_NAME,
    CONSOLE_CLOCK,
    CONSOLE_FAHRENHEIT,
    CONSOLE_LED,
    CONSOLE_SHUTDOWN,
    CONSOLE_DRIVE_F,
    CONSOLE_DRIVE_G
};

static std::string describe_shutdown(int minutes)
{
    return (minutes == 0) ? Translated("never") : DescribeWait(minutes * 60);
}

ConsoleMenu::ConsoleMenu(const MenuParts &parts) : m_parts(parts), m_clock(parts), m_lights(parts.menus)
{
}

void ConsoleMenu::Configure(const Layout *layout)
{
    m_clock.Configure(layout);
}

void ConsoleMenu::SetTime()
{
    m_clock.SetTime();
}

bool ConsoleMenu::Run(DashPreferences &preferences)
{
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        labels.Add(Say("Name: %1", ReadConsoleName()));
        labels.Add("Clock...");
        labels.Add(Say("Temperatures in: %1", preferences.shows_fahrenheit ? Translated("Fahrenheit") : Translated("Celsius")));
        labels.Add(Say("Front light: %1...", Translated(LedColorName(preferences.light.normal))));
        labels.Add(Say("Turn off in the dashboard after: %1", describe_shutdown(preferences.shutdown_minutes)));
        labels.AddSwitch("Drive F", preferences.drive_f);
        labels.AddSwitch("Drive G", preferences.drive_g);
        item = labels.Run(m_parts.menus, L"Console", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case CONSOLE_NAME:
            EditName();
            break;
        case CONSOLE_CLOCK:
            item = m_clock.Run(preferences) ? item : MENU_RESULT_CLOSE;
            break;
        case CONSOLE_FAHRENHEIT:
            preferences.shows_fahrenheit = !preferences.shows_fahrenheit;
            break;
        case CONSOLE_LED:
            item = m_lights.Run(preferences.light) ? item : MENU_RESULT_CLOSE;
            break;
        case CONSOLE_SHUTDOWN:
            preferences.shutdown_minutes = NextChoice(g_ShutdownChoices, ArrayLength(g_ShutdownChoices), preferences.shutdown_minutes);
            break;
        case CONSOLE_DRIVE_F:
            preferences.drive_f = !preferences.drive_f;
            break;
        case CONSOLE_DRIVE_G:
            preferences.drive_g = !preferences.drive_g;
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE;
}

void ConsoleMenu::EditName()
{
    const std::string old_name = ReadConsoleName();
    const KeyboardRequest request = {"Name of the console", old_name, CONSOLE_NAME_MAX, false};
    std::string name = old_name;
    AskRequiredText(m_parts, request, name);
    if (name != old_name && !SaveConsoleName(name))
    {
        m_parts.tools.dialogs.TellError("The name can't be saved.");
    }
}
