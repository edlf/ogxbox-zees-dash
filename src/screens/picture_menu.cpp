#include "picture_menu.h"
#include "setting_labels.h"
#include "text_utils.h"
#include "translation.h"

enum PictureItem
{
    PICTURE_FLICKER_FILTER,
    PICTURE_SOFTEN,
    PICTURE_POSITION
};

static std::string describe_placement(const ScreenPlacement &screen)
{
    const bool is_centered = screen.x == 0 && screen.y == 0;
    const bool is_full = screen.width == SCREEN_SIZE_FULL && screen.height == SCREEN_SIZE_FULL;
    const std::string position = is_centered ? Translated("centered") : FormatText("%d, %d", screen.x, screen.y);
    const std::string size = is_full ? Translated("full size") : FormatText("%d%% x %d%%", screen.width, screen.height);
    return position + ", " + size;
}

static std::string describe_flicker_filter(int strength)
{
    return (strength == 0) ? Translated("off") : FormatText(Translated("%d of %d"), strength, FLICKER_FILTER_MAX);
}

PictureMenu::PictureMenu(const ScreenTools &tools, MenuRunner &menus) : m_ui(tools.ui), m_menus(menus), m_position(tools)
{
}

void PictureMenu::Configure(const Layout *layout)
{
    m_position.Configure(layout);
}

bool PictureMenu::Run(DashPreferences &preferences)
{
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        labels.Add(Say("Flicker filter: %1", describe_flicker_filter(preferences.picture.flicker_filter)));
        labels.AddSwitch("Soften the picture", preferences.picture.is_soft);
        labels.Add(Say("Screen position: %1...", describe_placement(preferences.screen)));
        item = labels.Run(m_menus, L"Picture", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case PICTURE_FLICKER_FILTER:
            preferences.picture.flicker_filter = (preferences.picture.flicker_filter + 1) % (FLICKER_FILTER_MAX + 1);
            break;
        case PICTURE_SOFTEN:
            preferences.picture.is_soft = !preferences.picture.is_soft;
            break;
        case PICTURE_POSITION:
            m_position.Run(preferences);
            break;
        default:
            break;
        }
        m_ui.SetPicture(preferences.picture);
    }
    return item != MENU_RESULT_CLOSE;
}
