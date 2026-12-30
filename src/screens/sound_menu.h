#ifndef SOUND_MENU_H_
#define SOUND_MENU_H_

#include "dash_config.h"
#include "menu_runner.h"
#include "menu_sounds.h"
#include "music_queue.h"

// The dashboard's sound settings. The volumes are heard while they are chosen.
class SoundMenu
{
  public:
    SoundMenu(MenuRunner &menus, MusicQueue &music, MenuSounds &sounds) : m_menus(menus), m_music(music), m_sounds(sounds)
    {
    }
    // False once every menu closes (START)
    bool Run(DashPreferences &preferences);

  private:
    MenuRunner &m_menus;
    MusicQueue &m_music;
    MenuSounds &m_sounds;
};

#endif // SOUND_MENU_H_
