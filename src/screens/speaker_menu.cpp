#include "speaker_menu.h"
#include "console_labels.h"
#include "setting_labels.h"
#include "translation.h"

enum SpeakerItem
{
    SPEAKER_KIND,
    SPEAKER_DOLBY_DIGITAL,
    SPEAKER_DTS
};

// Stereo, Dolby Surround, mono
static unsigned long next_speakers(unsigned long audio_flags)
{
    const unsigned long speakers = XC_AUDIO_FLAGS_BASIC(audio_flags);
    const unsigned long next = (speakers == XC_AUDIO_FLAGS_MONO)       ? XC_AUDIO_FLAGS_STEREO
                               : (speakers == XC_AUDIO_FLAGS_SURROUND) ? XC_AUDIO_FLAGS_MONO
                                                                       : XC_AUDIO_FLAGS_SURROUND;
    return XC_AUDIO_FLAGS_ENCODED(audio_flags) | next;
}

bool RunSpeakerMenu(MenuRunner &menus, unsigned long &audio_flags)
{
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        labels.Add(Say("Speakers: %1", DescribeSpeakers(audio_flags)));
        labels.AddSwitch("Dolby Digital", (audio_flags & XC_AUDIO_FLAGS_ENABLE_AC3) != 0);
        labels.AddSwitch("DTS", (audio_flags & XC_AUDIO_FLAGS_ENABLE_DTS) != 0);
        item = labels.Run(menus, L"Speakers", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case SPEAKER_KIND:
            audio_flags = next_speakers(audio_flags);
            break;
        case SPEAKER_DOLBY_DIGITAL:
            audio_flags ^= XC_AUDIO_FLAGS_ENABLE_AC3;
            break;
        case SPEAKER_DTS:
            audio_flags ^= XC_AUDIO_FLAGS_ENABLE_DTS;
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE;
}
