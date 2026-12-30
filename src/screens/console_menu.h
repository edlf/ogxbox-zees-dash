#ifndef CONSOLE_MENU_H_
#define CONSOLE_MENU_H_

#include "clock_menu.h"
#include "light_menu.h"

// What the dashboard does with the console, changed in a copy. The name is the
// console's own and changes at once.
class ConsoleMenu
{
  public:
    explicit ConsoleMenu(const MenuParts &parts);
    void Configure(const Layout *layout);

    // False once every menu closes (START)
    bool Run(DashPreferences &preferences);
    void SetTime();

  private:
    void EditName();

    const MenuParts m_parts;
    ClockMenu m_clock;
    LightMenu m_lights;
};

#endif // CONSOLE_MENU_H_
