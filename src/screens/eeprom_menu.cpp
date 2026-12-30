#include "eeprom_menu.h"
#include "identity_menu.h"
#include "parental_menu.h"
#include "region_menu.h"
#include "setting_dialogs.h"
#include "setting_labels.h"
#include "speaker_menu.h"
#include "stored_settings.h"
#include "tv_menu.h"

enum EepromItem
{
    EEPROM_IDENTITY,
    EEPROM_REGION,
    EEPROM_TV,
    EEPROM_SPEAKERS,
    EEPROM_PARENTAL,
    EEPROM_IDLE,
    EEPROM_BACKUP
};

EepromMenu::EepromMenu(const EepromMenuParts &parts)
    : m_parts(parts.menu), m_backup(BackupMenuParts{parts.menu.tools.dialogs, parts.menu.menus, parts.files, parts.drives})
{
}

bool EepromMenu::Run(EepromCopy &eeprom, const std::string &dashboard_language)
{
    MenuRunner &menus = m_parts.menus;
    DialogPresenter &dialogs = m_parts.tools.dialogs;
    const bool is_read = !eeprom.identity.serial_number.empty();
    bool open = true;
    int item = is_read ? EEPROM_IDENTITY : EEPROM_REGION;
    while (item >= 0 && open)
    {
        const unsigned int flags = ReadStoredNumber(STORED_FLAGS);
        SettingLabels labels;
        labels.Add("Identity...", is_read);
        labels.Add("Region and language...");
        labels.Add("TV...");
        labels.Add("Speakers...");
        labels.Add("Parental control...");
        labels.AddSwitch("Turn off in games when idle", (flags & FLAG_TURNS_OFF_WHEN_IDLE) != 0);
        labels.Add("Backup...", is_read);
        item = labels.Run(menus, L"EEPROM", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case EEPROM_IDENTITY:
            open = RunIdentityMenu(m_parts, eeprom.identity);
            break;
        case EEPROM_REGION:
            open = RunRegionMenu(menus, dialogs, dashboard_language);
            break;
        case EEPROM_TV:
            open = RunTvMenu(menus, eeprom.video);
            break;
        case EEPROM_SPEAKERS:
            open = RunSpeakerMenu(menus, eeprom.audio_flags);
            break;
        case EEPROM_PARENTAL:
            open = RunParentalMenu(menus, dialogs);
            break;
        case EEPROM_IDLE:
            TellUnsaved(dialogs, SaveStoredNumber(STORED_FLAGS, flags ^ FLAG_TURNS_OFF_WHEN_IDLE));
            break;
        case EEPROM_BACKUP:
            open = m_backup.Run(eeprom);
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE && open;
}
