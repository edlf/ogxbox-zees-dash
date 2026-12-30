#ifndef PICTURE_MENU_H_
#define PICTURE_MENU_H_

#include "dash_config.h"
#include "menu_runner.h"
#include "screen_position_editor.h"

// How the dashboard's picture reaches the TV, changed in a copy and seen at once
class PictureMenu
{
  public:
    PictureMenu(const ScreenTools &tools, MenuRunner &menus);
    void Configure(const Layout *layout);

    // False once every menu closes (START)
    bool Run(DashPreferences &preferences);

  private:
    Renderer &m_ui;
    MenuRunner &m_menus;
    ScreenPositionEditor m_position;
};

#endif // PICTURE_MENU_H_
