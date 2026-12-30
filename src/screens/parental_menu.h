#ifndef PARENTAL_MENU_H_
#define PARENTAL_MENU_H_

#include "dialog_presenter.h"
#include "menu_runner.h"

// The console's parental control, changed at once. False once every menu closes
// (START).
bool RunParentalMenu(MenuRunner &menus, DialogPresenter &dialogs);

#endif // PARENTAL_MENU_H_
