#ifndef IDENTITY_MENU_H_
#define IDENTITY_MENU_H_

#include "eeprom_image.h"
#include "menu_parts.h"

// What makes the console this one, changed in a copy. Only for an identity that
// could be read. False once every menu closes (START).
bool RunIdentityMenu(const MenuParts &parts, ConsoleIdentity &identity);

#endif // IDENTITY_MENU_H_
