#include "language_menu.h"
#include "dash_config.h"
#include "languages.h"
#include "setting_labels.h"
#include "translation.h"
#include <algorithm>

std::string DescribeLanguage(const std::string &language)
{
    return Translated(language);
}

void ChooseLanguage(MenuRunner &menus, std::string &language)
{
    std::vector<std::string> languages = DashboardLanguages();
    languages.insert(languages.begin(), AUTOMATIC_LANGUAGE);
    SettingLabels labels;
    labels.Add("The console's language");
    for (size_t i = 1; i < languages.size(); i++)
    {
        labels.Add(languages[i]);
    }
    const size_t current = std::find(languages.begin(), languages.end(), language) - languages.begin();
    const int chosen = labels.Run(menus, L"Language", current < languages.size() ? (int)current : 0, MENU_FOOTER_SUBMENU);
    if (chosen >= 0)
    {
        language = languages[chosen];
        UseLanguage(language);
    }
}
