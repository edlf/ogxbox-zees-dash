#ifndef GAMES_MENU_H_
#define GAMES_MENU_H_

#include "dash_config.h"
#include "menu_parts.h"
#include "shortcuts_menu.h"

// What the home screen's menu and its games offer, changed in a copy
class GamesMenu
{
  public:
    explicit GamesMenu(const MenuParts &parts);

    // False once every menu closes (START)
    bool Run(DashPreferences &preferences);
    // Which button starts action. False if none was chosen.
    bool AssignShortcut(const std::string &action, DashPreferences &preferences);

  private:
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    Keyboard &m_keyboard;
    ShortcutsMenu m_shortcuts;
};

#endif // GAMES_MENU_H_
