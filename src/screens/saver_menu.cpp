#include "saver_menu.h"
#include "array_length.h"
#include "path_utils.h"
#include "setting_labels.h"
#include "text_utils.h"
#include "video_player.h"
#include "translation.h"

static const int g_WaitChoices[] = {0, 60, 180, 300, 600, 1800};
static const size_t SAVER_TEXT_MAX = 60;

enum SaverItem
{
    SAVER_ITEM_WAIT,
    SAVER_ITEM_KIND,
    SAVER_ITEM_TEXT,
    SAVER_ITEM_VIDEO,
    SAVER_ITEM_PICTURES,
    SAVER_ITEM_MUSIC,
    SAVER_ITEM_TRY
};

SaverMenu::SaverMenu(const SaverMenuParts &parts) : m_menus(parts.menus), m_keyboard(parts.keyboard), m_files(parts.files), m_saver(parts.saver)
{
}

static std::string describe_kind(SaverKind kind)
{
    static const char *const names[SAVER_KIND_COUNT] = {"the clock", "a text", "a video", "pictures"};
    return Translated(names[kind]);
}

static std::string describe_choice(const std::string &value)
{
    return (value.empty() ? std::string(Translated("none")) : FileNameOf(value)) + "...";
}

bool SaverMenu::Run(SaverSettings &settings)
{
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        labels.Add(Say("Starts after: %1", DescribeWait(settings.seconds)));
        labels.Add(Say("Shows: %1", describe_kind(settings.kind)));
        labels.Add(Say("Text: %1...", settings.text.empty() ? std::string(Translated("none")) : settings.text));
        labels.Add(Say("Video: %1", describe_choice(settings.video)));
        labels.Add(Say("Pictures from: %1", describe_choice(settings.pictures)));
        labels.AddSwitch("Music goes on", settings.keeps_music);
        labels.Add("Try it");
        item = labels.Run(m_menus, L"Screen saver", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case SAVER_ITEM_WAIT:
            settings.seconds = NextChoice(g_WaitChoices, ArrayLength(g_WaitChoices), settings.seconds);
            break;
        case SAVER_ITEM_KIND:
            settings.kind = (SaverKind)((settings.kind + 1) % SAVER_KIND_COUNT);
            break;
        case SAVER_ITEM_TEXT:
            ChooseText(settings);
            break;
        case SAVER_ITEM_VIDEO:
            ChooseVideo(settings);
            break;
        case SAVER_ITEM_PICTURES:
            ChoosePictures(settings);
            break;
        case SAVER_ITEM_MUSIC:
            settings.keeps_music = !settings.keeps_music;
            break;
        case SAVER_ITEM_TRY:
            m_saver.Run(settings);
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE;
}

void SaverMenu::ChooseText(SaverSettings &settings)
{
    const KeyboardRequest request = {"Text of the screen saver", settings.text, SAVER_TEXT_MAX, false};
    if (m_keyboard.Run(request, settings.text))
    {
        settings.kind = SAVER_TEXT;
    }
}

void SaverMenu::ChooseVideo(SaverSettings &settings)
{
    const FileQuestion question = {"Which video?", VIDEO_EXTENSIONS, settings.video};
    if (m_files.Run(question, settings.video))
    {
        settings.kind = SAVER_VIDEO;
    }
}

void SaverMenu::ChoosePictures(SaverSettings &settings)
{
    const FileQuestion question = {"Which folder?", NULL, settings.pictures};
    if (m_files.Run(question, settings.pictures))
    {
        settings.kind = SAVER_PICTURES;
    }
}
