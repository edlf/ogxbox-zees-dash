#include "sound_menu.h"
#include "array_length.h"
#include "setting_labels.h"
#include "text_utils.h"
#include "translation.h"

static const int g_VolumeChoices[] = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100};

enum SoundItem
{
    SOUND_AT_START,
    SOUND_MUSIC,
    SOUND_MENU
};

static std::string describe_volume(int percent)
{
    return (percent == 0) ? Translated("off") : FormatText("%d%%", percent);
}

static std::string describe_start(StartMusic music)
{
    static const char *const names[START_MUSIC_COUNT] = {"off", "the music folder", "all soundtracks"};
    return Translated(names[music]);
}

bool SoundMenu::Run(DashPreferences &preferences)
{
    VolumeSettings &volume = preferences.volume;
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        labels.Add(Say("Music at the start: %1", describe_start(preferences.music.at_start)));
        labels.Add(Say("Music and videos: %1", describe_volume(volume.music)));
        labels.Add(Say("Menu sounds: %1", describe_volume(volume.menu)));
        item = labels.Run(m_menus, L"Sound", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case SOUND_AT_START:
            preferences.music.at_start = (StartMusic)((preferences.music.at_start + 1) % START_MUSIC_COUNT);
            break;
        case SOUND_MUSIC:
            volume.music = NextChoice(g_VolumeChoices, ArrayLength(g_VolumeChoices), volume.music);
            m_music.SetVolume(volume.music);
            break;
        case SOUND_MENU:
            volume.menu = NextChoice(g_VolumeChoices, ArrayLength(g_VolumeChoices), volume.menu);
            m_sounds.SetVolume(volume.menu);
            m_sounds.PlayExample();
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE;
}
