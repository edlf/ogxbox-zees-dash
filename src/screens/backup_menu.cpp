#include "backup_menu.h"
#include "disk_key_warning.h"
#include "eeprom_store.h"
#include "path_utils.h"
#include "setting_labels.h"
#include "translation.h"

enum BackupItem
{
    BACKUP_MAKE,
    BACKUP_RESTORE,
    BACKUP_RESET
};

BackupMenu::BackupMenu(const BackupMenuParts &parts) : m_dialogs(parts.dialogs), m_menus(parts.menus), m_files(parts.files), m_drives(parts.drives)
{
}

bool BackupMenu::Run(EepromCopy &eeprom)
{
    bool open = true;
    int item = 0;
    while (item >= 0 && open)
    {
        SettingLabels labels;
        labels.Add("Back up");
        labels.Add("Restore a backup...");
        labels.Add("Reset the owner's settings...");
        item = labels.Run(m_menus, L"Backup", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case BACKUP_MAKE:
            BackUp();
            break;
        case BACKUP_RESTORE:
            ChooseBackup(eeprom.backup);
            open = eeprom.backup.empty();
            break;
        case BACKUP_RESET:
            eeprom.wants_reset = AskReset();
            open = !eeprom.wants_reset;
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE && open;
}

void BackupMenu::BackUp()
{
    std::string path;
    const std::string problem = BackUpEeprom(path);
    if (problem.empty())
    {
        m_dialogs.Tell("EEPROM", Say("The backup is %1. Keep a copy of it on a PC.", ShownPath(m_drives.DisplayPath(path))));
    }
    else
    {
        m_dialogs.TellError(problem);
    }
}

void BackupMenu::ChooseBackup(std::string &backup)
{
    static const char QUESTION[] = "Everything in the EEPROM becomes like in %1, and the console restarts. Don't turn it off meanwhile.";
    const FileQuestion question = {"Which backup?", " bin ", m_drives.DisplayPath(EepromBackupFolder())};
    std::string path;
    if (!m_files.Run(question, path))
    {
        return;
    }
    const std::string problem = CheckEepromBackup(path);
    if (!problem.empty())
    {
        m_dialogs.TellError(problem);
        return;
    }
    const std::string warning = HasOtherHardDiskKey(path) ? " " + DiskKeyWarning() : "";
    if (m_dialogs.Ask("Restore the EEPROM", Say(QUESTION, FileNameOf(path)) + warning, "Restore"))
    {
        backup = path;
    }
}

bool BackupMenu::AskReset()
{
    static const char QUESTION[] = "The language, time zone, TV, sound, parental control and the other settings become like in a new console, which restarts. "
                                   "The serial number, the keys and the game region stay. The EEPROM is backed up first.";
    return m_dialogs.Ask("Reset the owner's settings?", QUESTION, "Reset");
}
