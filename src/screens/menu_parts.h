#ifndef MENU_PARTS_H_
#define MENU_PARTS_H_

#include "dialog_presenter.h"
#include "keyboard.h"
#include "menu_runner.h"

// What a menu with settings needs to show itself and to ask for texts
struct MenuParts
{
    ScreenTools tools;
    MenuRunner &menus;
    Keyboard &keyboard;
};

#endif // MENU_PARTS_H_
