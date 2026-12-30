#ifndef SHORTCUTS_MENU_H_
#define SHORTCUTS_MENU_H_

#include "dash_config.h"
#include "dialog_presenter.h"
#include "menu_runner.h"
#include <string>

// What starts when a button is held while the dashboard starts
class ShortcutsMenu
{
  public:
    ShortcutsMenu(DialogPresenter &dialogs, MenuRunner &menus);

    // Shows and clears them. False once every menu closes (START).
    bool Run(DashPreferences &preferences);
    // Asks for action's button. False if none was chosen.
    bool Assign(const std::string &action, DashPreferences &preferences);

  private:
    int ChooseButton(const DashPreferences &preferences, int button, LPCWSTR footer);

    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
};

#endif // SHORTCUTS_MENU_H_
