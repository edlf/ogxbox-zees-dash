#ifndef APPEARANCE_MENU_H_
#define APPEARANCE_MENU_H_

#include "dash_config.h"
#include "menu_parts.h"
#include "saver_menu.h"

// The dashboard's look, changed in a copy
class AppearanceMenu
{
  public:
    AppearanceMenu(const MenuParts &parts, const SaverMenuParts &saver);

    // False once every menu closes (START)
    bool Run(DashPreferences &preferences);

  private:
    Renderer &m_ui;
    MenuRunner &m_menus;
    SaverMenu m_saver;
};

#endif // APPEARANCE_MENU_H_
