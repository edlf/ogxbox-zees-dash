#ifndef CLOCK_MENU_H_
#define CLOCK_MENU_H_

#include "clock_editor.h"
#include "dash_config.h"
#include "menu_parts.h"

// The clock's settings. The time is the console's own and changes at once; the
// time server's are the dashboard's, for the caller to save.
class ClockMenu
{
  public:
    explicit ClockMenu(const MenuParts &parts);
    void Configure(const Layout *layout);

    // False once every menu closes (START)
    bool Run(DashPreferences &preferences);
    void SetTime();

  private:
    void EditServer(DashPreferences &preferences);
    void SetFromServer(const DashPreferences &preferences);

    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    Keyboard &m_keyboard;
    ClockEditor m_editor;
};

#endif // CLOCK_MENU_H_
