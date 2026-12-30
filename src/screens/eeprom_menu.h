#ifndef EEPROM_MENU_H_
#define EEPROM_MENU_H_

#include "backup_menu.h"
#include "menu_parts.h"

struct EepromMenuParts
{
    MenuParts menu;
    FilePicker &files;
    const Drives &drives;
};

// Everything the console keeps in its EEPROM
class EepromMenu
{
  public:
    explicit EepromMenu(const EepromMenuParts &parts);

    // dashboard_language is the preference: it can be the console's. False once
    // every menu closes (START), or to restore a backup or reset.
    bool Run(EepromCopy &eeprom, const std::string &dashboard_language);

  private:
    const MenuParts m_parts;
    BackupMenu m_backup;
};

#endif // EEPROM_MENU_H_
