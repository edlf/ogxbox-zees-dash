#include "region_menu.h"
#include "array_length.h"
#include "console_clock.h"
#include "console_labels.h"
#include "languages.h"
#include "setting_dialogs.h"
#include "setting_labels.h"
#include "stored_settings.h"
#include "translation.h"

static const int g_DvdRegions[] = {0, 1, 2, 3, 4, 5, 6};

enum RegionItem
{
    REGION_DVD,
    REGION_LANGUAGE,
    REGION_ZONE,
    REGION_DAYLIGHT
};

static void choose_language(MenuRunner &menus, DialogPresenter &dialogs, const std::string &dashboard_language)
{
    SettingLabels labels;
    for (unsigned int i = XC_LANGUAGE_ENGLISH; i <= XC_LANGUAGE_PORTUGUESE; i++)
    {
        labels.Add(LanguageNameOf(i));
    }
    const unsigned int current = ReadStoredNumber(STORED_LANGUAGE);
    const int start = LanguageNameOf(current).empty() ? 0 : (int)(current - XC_LANGUAGE_ENGLISH);
    const int chosen = labels.Run(menus, L"The console's language", start, MENU_FOOTER_SUBMENU);
    if (chosen >= 0)
    {
        TellUnsaved(dialogs, SaveStoredNumber(STORED_LANGUAGE, chosen + XC_LANGUAGE_ENGLISH));
        UseLanguage(dashboard_language);
    }
}

static void choose_zone(MenuRunner &menus, DialogPresenter &dialogs)
{
    SettingLabels labels;
    for (int i = 0; i < TimeZoneCount(); i++)
    {
        labels.Add(TimeZoneLabel(i));
    }
    const int current = FindTimeZone(ReadTimeZone());
    const int chosen = labels.Run(menus, L"Time zone", (current < 0) ? 0 : current, MENU_FOOTER_SUBMENU);
    if (chosen >= 0 && chosen != current && !SaveTimeZone(TimeZoneSettings(chosen)))
    {
        dialogs.TellError("The time zone can't be saved.");
    }
}

bool RunRegionMenu(MenuRunner &menus, DialogPresenter &dialogs, const std::string &dashboard_language)
{
    int item = 0;
    while (item >= 0)
    {
        const unsigned int dvd_region = ReadStoredNumber(STORED_DVD_REGION);
        const std::string language = LanguageNameOf(ReadStoredNumber(STORED_LANGUAGE));
        SettingLabels labels;
        labels.Add(Say("DVD region: %1", DescribeDvdRegion(dvd_region)));
        labels.Add(Say("Console's language: %1...", Translated(language.empty() ? "not set" : language)));
        labels.Add(Say("Time zone: %1", DescribeTimeZone(ReadTimeZone())));
        labels.AddSwitch("Daylight saving time", IsDaylightTimeOn());
        item = labels.Run(menus, L"Region and language", item, MENU_FOOTER_SUBMENU);

        switch (item)
        {
        case REGION_DVD:
            TellUnsaved(dialogs, SaveStoredNumber(STORED_DVD_REGION, NextChoice(g_DvdRegions, ArrayLength(g_DvdRegions), dvd_region)));
            break;
        case REGION_LANGUAGE:
            choose_language(menus, dialogs, dashboard_language);
            break;
        case REGION_ZONE:
            choose_zone(menus, dialogs);
            break;
        case REGION_DAYLIGHT:
            TellUnsaved(dialogs, SaveDaylightTime(!IsDaylightTimeOn()));
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE;
}
