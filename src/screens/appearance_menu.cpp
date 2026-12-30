#include "appearance_menu.h"
#include "language_menu.h"
#include "setting_labels.h"
#include "text_utils.h"
#include "theme_menu.h"
#include "translation.h"

enum AppearanceItem
{
    APPEARANCE_THEME,
    APPEARANCE_LANGUAGE,
    APPEARANCE_TEXT_SIZE,
    APPEARANCE_ANIMATIONS,
    APPEARANCE_PREVIEWS,
    APPEARANCE_SCREEN_SAVER
};

static std::string describe_previews(PreviewMode mode)
{
    static const char *const names[PREVIEW_MODE_COUNT] = {"with sound", "without sound", "off"};
    return Translated(names[mode]);
}

AppearanceMenu::AppearanceMenu(const MenuParts &parts, const SaverMenuParts &saver) : m_ui(parts.tools.ui), m_menus(parts.menus), m_saver(saver)
{
}

bool AppearanceMenu::Run(DashPreferences &preferences)
{
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        labels.Add(FormatText(Translated("Theme: %ls..."), m_ui.GetTheme().name));
        labels.Add(Say("Language: %1...", DescribeLanguage(preferences.language)));
        labels.Add(Say("Text size: %1", Translated(TextSizeName(preferences.text_size))));
        labels.AddSwitch("Menu animations", preferences.animations);
        labels.Add(Say("Preview videos: %1", describe_previews(preferences.previews)));
        labels.Add(Say("Screen saver: %1...", DescribeWait(preferences.saver.seconds)));
        item = labels.Run(m_menus, L"Appearance", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case APPEARANCE_THEME:
            ChooseTheme(m_menus, m_ui, preferences);
            break;
        case APPEARANCE_LANGUAGE:
            ChooseLanguage(m_menus, preferences.language);
            break;
        case APPEARANCE_TEXT_SIZE:
            preferences.text_size = (TextSize)((preferences.text_size + 1) % TEXT_SIZE_COUNT);
            break;
        case APPEARANCE_ANIMATIONS:
            preferences.animations = !preferences.animations;
            break;
        case APPEARANCE_PREVIEWS:
            preferences.previews = (PreviewMode)((preferences.previews + 1) % PREVIEW_MODE_COUNT);
            break;
        case APPEARANCE_SCREEN_SAVER:
            item = m_saver.Run(preferences.saver) ? item : MENU_RESULT_CLOSE;
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE;
}
