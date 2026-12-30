#ifndef BACKUP_MENU_H_
#define BACKUP_MENU_H_

#include "drives.h"
#include "eeprom_copy.h"
#include "file_picker.h"
#include "menu_runner.h"

struct BackupMenuParts
{
    DialogPresenter &dialogs;
    MenuRunner &menus;
    FilePicker &files;
    const Drives &drives;
};

// Backs the EEPROM up. What to restore or to reset goes into the copy.
class BackupMenu
{
  public:
    explicit BackupMenu(const BackupMenuParts &parts);

    // False once every menu closes (START), or to restore or reset
    bool Run(EepromCopy &eeprom);

  private:
    void BackUp();
    void ChooseBackup(std::string &backup);
    bool AskReset();

    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    FilePicker &m_files;
    const Drives &m_drives;
};

#endif // BACKUP_MENU_H_
