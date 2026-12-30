#ifndef SETTINGS_MENU_H_
#define SETTINGS_MENU_H_

#include "appearance_menu.h"
#include "console_menu.h"
#include "dash_config.h"
#include "discs_menu.h"
#include "eeprom_menu.h"
#include "games_menu.h"
#include "menu_parts.h"
#include "network_menu.h"
#include "picture_menu.h"
#include "sound_menu.h"

struct SettingsParts
{
    MenuParts menu;
    MusicQueue &music;
    MenuSounds &sounds;
    FilePicker &files;
    ScreenSaver &saver;
    const Drives &drives;
};

struct SettingsCopy
{
    FtpSettings ftp;
    DashPreferences preferences;
    EepromCopy eeprom;
    NetSettings network;
};

// The settings, changed in copies: the caller compares, applies and saves
class SettingsMenu
{
  public:
    explicit SettingsMenu(const SettingsParts &parts);
    void Configure(const Layout *layout);

    void Run(SettingsCopy &settings);
    // Only the themes
    void RunThemes(DashPreferences &preferences);
    void SetTime();
    // Which button starts action. False if none was chosen.
    bool AssignShortcut(const std::string &action, DashPreferences &preferences);

  private:
    Renderer &m_ui;
    MenuRunner &m_menus;
    AppearanceMenu m_appearance;
    PictureMenu m_picture;
    SoundMenu m_sound;
    GamesMenu m_games;
    DiscsMenu m_discs;
    NetworkMenu m_network;
    ConsoleMenu m_console;
    EepromMenu m_eeprom;
};

#endif // SETTINGS_MENU_H_
