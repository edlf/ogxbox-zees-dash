#include "parental_menu.h"
#include "console_labels.h"
#include "setting_dialogs.h"
#include "setting_labels.h"
#include "stored_settings.h"
#include "translation.h"

enum ParentalItem
{
    PARENTAL_GAMES,
    PARENTAL_MOVIES,
    PARENTAL_PASSCODE
};

// The next, or every one after the lowest
static bool change_rating(StoredSetting setting, unsigned int lowest)
{
    return SaveStoredNumber(setting, (ReadStoredNumber(setting) + 1) % (lowest + 1));
}

static bool remove_passcode(DialogPresenter &dialogs)
{
    return !dialogs.Ask("Passcode", "The Xbox dashboard won't ask for it any more, and a new one can be set there.", "Remove") ||
           SaveStoredNumber(STORED_PASSCODE, 0);
}

bool RunParentalMenu(MenuRunner &menus, DialogPresenter &dialogs)
{
    int item = 0;
    while (item >= 0)
    {
        const bool has_passcode = ReadStoredNumber(STORED_PASSCODE) != 0;
        SettingLabels labels;
        labels.Add(Say("Games: %1", DescribeGameRating(ReadStoredNumber(STORED_GAME_RATING))));
        labels.Add(Say("Movies: %1", DescribeMovieRating(ReadStoredNumber(STORED_MOVIE_RATING))));
        labels.Add(has_passcode ? "Remove the passcode" : "No passcode", has_passcode);
        item = labels.Run(menus, L"Parental control", item, MENU_FOOTER_SUBMENU);

        bool is_saved = true;
        switch (item)
        {
        case PARENTAL_GAMES:
            is_saved = change_rating(STORED_GAME_RATING, XC_PC_ESRB_EARLY_CHILDHOOD);
            break;
        case PARENTAL_MOVIES:
            is_saved = change_rating(STORED_MOVIE_RATING, MOVIE_RATING_LOWEST);
            break;
        case PARENTAL_PASSCODE:
            is_saved = remove_passcode(dialogs);
            break;
        default:
            break;
        }
        TellUnsaved(dialogs, is_saved);
    }
    return item != MENU_RESULT_CLOSE;
}
