#ifndef GAME_FOLDERS_H_
#define GAME_FOLDERS_H_

// What may be done with the games found in a menu's folders. No XDK headers.

#include "dash_config.h"
#include <string>

// The folder deleting the game xbe removes: one directly in a game folder of
// the menu, holding neither another game folder nor dashboard_folder. Empty
// if there is none, so nothing else is ever offered.
std::string DeletableGameFolder(const MenuEntry &menu, const std::string &xbe, const std::string &dashboard_folder);

#endif // GAME_FOLDERS_H_
