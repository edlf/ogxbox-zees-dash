#ifndef TV_MENU_H_
#define TV_MENU_H_

#include "console_video.h"
#include "menu_runner.h"

// The console's own TV settings, changed in a copy. False once every menu closes
// (START).
bool RunTvMenu(MenuRunner &menus, ConsoleVideo &video);

#endif // TV_MENU_H_
