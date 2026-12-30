#include "games_menu.h"
#include "setting_labels.h"
#include "translation.h"
#include "web_address.h"

enum GamesItem
{
    GAMES_EDIT_MENU,
    GAMES_RECENT,
    GAMES_SHORTCUTS,
    GAMES_DELETE,
    GAMES_MEDIA
};

GamesMenu::GamesMenu(const MenuParts &parts)
    : m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_keyboard(parts.keyboard), m_shortcuts(parts.tools.dialogs, parts.menus)
{
}

bool GamesMenu::AssignShortcut(const std::string &action, DashPreferences &preferences)
{
    return m_shortcuts.Assign(action, preferences);
}

bool GamesMenu::Run(DashPreferences &preferences)
{
    MenuOptions &options = preferences.menu;
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        labels.AddSwitch("Editing the menu", options.can_edit);
        labels.AddSwitch("Recent list", options.has_recent);
        labels.Add("Button shortcuts...");
        labels.AddSwitch("Deleting games", options.can_delete);
        labels.Add(Say("Pictures and videos from: %1", options.media_server.empty() ? Translated("nowhere") : options.media_server));
        item = labels.Run(m_menus, L"Menu and games", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case GAMES_EDIT_MENU:
            options.can_edit = !options.can_edit;
            break;
        case GAMES_RECENT:
            options.has_recent = !options.has_recent;
            break;
        case GAMES_SHORTCUTS:
            item = m_shortcuts.Run(preferences) ? item : MENU_RESULT_CLOSE;
            break;
        case GAMES_DELETE:
            options.can_delete = !options.can_delete;
            break;
        case GAMES_MEDIA:
            AskWebAddress(m_keyboard, m_dialogs, "Address of the folder with them", options.media_server);
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE;
}
