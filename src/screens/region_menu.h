#ifndef REGION_MENU_H_
#define REGION_MENU_H_

#include "dialog_presenter.h"
#include "menu_runner.h"
#include <string>

// The console's own DVD region, language and time zone, changed at once.
// dashboard_language is the preference: it can be the console's. False once every
// menu closes (START).
bool RunRegionMenu(MenuRunner &menus, DialogPresenter &dialogs, const std::string &dashboard_language);

#endif // REGION_MENU_H_
