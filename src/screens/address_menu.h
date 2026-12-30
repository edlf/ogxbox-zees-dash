#ifndef ADDRESS_MENU_H_
#define ADDRESS_MENU_H_

#include "menu_parts.h"
#include "net_settings.h"

// The console's address and DNS servers, changed in a copy
class AddressMenu
{
  public:
    explicit AddressMenu(const MenuParts &parts);

    // settings are valid afterwards. False once every menu closes (START).
    bool Run(NetSettings &settings);

  private:
    int RunOnce(NetSettings &settings, int item);

    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    Keyboard &m_keyboard;
};

#endif // ADDRESS_MENU_H_
