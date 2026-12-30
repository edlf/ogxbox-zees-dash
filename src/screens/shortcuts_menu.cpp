#include "shortcuts_menu.h"
#include "menu_action.h"
#include "setting_labels.h"
#include "translation.h"

static const char HOW_TO_ASSIGN[] =
    "To give this button something to start, select it in the menu, press START and choose \"Start with a button\". The remote's work on the home screen.";

ShortcutsMenu::ShortcutsMenu(DialogPresenter &dialogs, MenuRunner &menus) : m_dialogs(dialogs), m_menus(menus)
{
}

int ShortcutsMenu::ChooseButton(const DashPreferences &preferences, int button, LPCWSTR footer)
{
    SettingLabels labels;
    for (int i = 0; i < SHORTCUT_COUNT; i++)
    {
        const std::string &action = preferences.shortcuts[i];
        labels.Add(Say("%1: %2", Translated(ShortcutButtonName(i)), action.empty() ? Translated("nothing") : DescribeMenuAction(action)));
    }
    return labels.Run(m_menus, L"Held at the start, or on the remote", button, footer);
}

bool ShortcutsMenu::Run(DashPreferences &preferences)
{
    int button = 0;
    while (button >= 0)
    {
        button = ChooseButton(preferences, button, MENU_FOOTER_SUBMENU);
        if (button < 0)
        {
            break;
        }
        std::string &action = preferences.shortcuts[button];
        const std::string name = ShortcutButtonName(button);
        if (action.empty())
        {
            m_dialogs.Tell(name, HOW_TO_ASSIGN);
        }
        else if (m_dialogs.Ask(name, Say("Don't start %1 with this button any more?", DescribeMenuAction(action)), "Clear"))
        {
            action.erase();
        }
    }
    return button != MENU_RESULT_CLOSE;
}

bool ShortcutsMenu::Assign(const std::string &action, DashPreferences &preferences)
{
    const int button = ChooseButton(preferences, 0, MENU_FOOTER_TOP_LEVEL);
    if (button < 0)
    {
        return false;
    }
    preferences.shortcuts[button] = action;
    return true;
}
