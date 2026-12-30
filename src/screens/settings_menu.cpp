#include "settings_menu.h"
#include "setting_labels.h"
#include "theme_menu.h"

SettingsMenu::SettingsMenu(const SettingsParts &parts)
    : m_ui(parts.menu.tools.ui), m_menus(parts.menu.menus), m_appearance(parts.menu, SaverMenuParts{m_menus, parts.menu.keyboard, parts.files, parts.saver}),
      m_picture(parts.menu.tools, m_menus), m_sound(m_menus, parts.music, parts.sounds), m_games(parts.menu), m_discs(m_menus, parts.files),
      m_network(parts.menu), m_console(parts.menu), m_eeprom(EepromMenuParts{parts.menu, parts.files, parts.drives})
{
}

void SettingsMenu::Configure(const Layout *layout)
{
    m_picture.Configure(layout);
    m_console.Configure(layout);
}

void SettingsMenu::RunThemes(DashPreferences &preferences)
{
    ChooseTheme(m_menus, m_ui, preferences);
}

void SettingsMenu::SetTime()
{
    m_console.SetTime();
}

bool SettingsMenu::AssignShortcut(const std::string &action, DashPreferences &preferences)
{
    return m_games.AssignShortcut(action, preferences);
}

enum SettingItem
{
    SETTING_APPEARANCE,
    SETTING_PICTURE,
    SETTING_SOUND,
    SETTING_GAMES,
    SETTING_DISCS,
    SETTING_NETWORK,
    SETTING_CONSOLE,
    SETTING_EEPROM
};

void SettingsMenu::Run(SettingsCopy &settings)
{
    int item = 0;
    bool open = true;
    while (open)
    {
        SettingLabels labels;
        labels.Add("Appearance...");
        labels.Add("Picture...");
        labels.Add("Sound...");
        labels.Add("Menu and games...");
        labels.Add("Discs...");
        labels.Add("Network...");
        labels.Add("Console...");
        labels.Add("EEPROM...");
        item = labels.Run(m_menus, L"Settings", item, MENU_FOOTER_TOP_LEVEL);

        switch (item)
        {
        case SETTING_APPEARANCE:
            open = m_appearance.Run(settings.preferences);
            break;
        case SETTING_PICTURE:
            open = m_picture.Run(settings.preferences);
            break;
        case SETTING_SOUND:
            open = m_sound.Run(settings.preferences);
            break;
        case SETTING_GAMES:
            open = m_games.Run(settings.preferences);
            break;
        case SETTING_DISCS:
            open = m_discs.Run(settings.preferences);
            break;
        case SETTING_NETWORK:
            open = m_network.Run(settings.network, settings.ftp);
            break;
        case SETTING_CONSOLE:
            open = m_console.Run(settings.preferences);
            break;
        case SETTING_EEPROM:
            open = m_eeprom.Run(settings.eeprom, settings.preferences.language);
            break;
        default:
            open = false;
            break;
        }
    }
}
