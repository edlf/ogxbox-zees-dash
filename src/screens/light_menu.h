#ifndef LIGHT_MENU_H_
#define LIGHT_MENU_H_

#include "front_light.h"
#include "menu_runner.h"

// The front light's colors. Each is shown on the console when it's chosen.
class LightMenu
{
  public:
    explicit LightMenu(MenuRunner &menus) : m_menus(menus)
    {
    }
    // False once every menu closes (START)
    bool Run(LightSettings &settings);

  private:
    MenuRunner &m_menus;
};

#endif // LIGHT_MENU_H_
