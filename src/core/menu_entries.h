#ifndef MENU_ENTRIES_H_
#define MENU_ENTRIES_H_

// The "menu" of Config.json: an array of items and lists. No XDK headers.

#include "json_document.h"
#include "video_standard.h"
#include <string>
#include <vector>

// Longest text that can be typed for an entry, like its password
const size_t ENTRY_TEXT_MAX = 250;

struct MenuEntry
{
    MenuEntry() : is_list(false), in_config(false), is_protected(false), tv_standard(STANDARD_UNKNOWN), sorted(true), batch(false)
    {
    }

    bool is_list;
    std::string text;
    std::string icon;    // Empty: found next to the xbe, or in it
    std::string preview; // A video. Empty: found next to the xbe
    std::string password;
    bool is_protected; // It has one, or a list it's in

    bool in_config;         // Not a game that was found in a folder
    std::vector<int> place; // There: its index in each list on the way, none for the whole menu

    // Items
    std::string action;
    std::string first_argument;
    std::string second_argument;
    VideoStandard tv_standard; // For a program. Unknown: as the settings say

    // Lists
    bool sorted; // Kept, but not used, for a batch
    bool batch; // Selecting it runs its items in order
    std::vector<std::string> game_folders;
    std::vector<MenuEntry> entries;

    // A batch runs in the order it's written
    bool IsShownSorted() const
    {
        return sorted && !batch;
    }
};

// Everything but the place and a list's entries
bool HasSameSettings(const MenuEntry &a, const MenuEntry &b);

// By text, without case. UnleashX drops entries with the same text; here they all
// stay, so no game is hidden.
void SortMenuEntries(std::vector<MenuEntry> &entries);

// The whole menu as a list
MenuEntry ReadMenuEntries(const JsonValue &menu);
// The list with that place in it, as ReadMenuEntries() read it
const MenuEntry &FindMenuList(const MenuEntry &menu, const std::vector<int> &place);

// The entry with that place, which has to exist
JsonValue &FindMenuNode(JsonValue &menu, const std::vector<int> &place);
// The array a list's own entries are in
JsonValue &ItemsOfMenuList(JsonValue &menu, const std::vector<int> &place);
// Only what is different, so the rest stays as it was typed. A list's entries
// aren't written.
void WriteMenuEntry(const MenuEntry &entry, JsonValue &node);

#endif // MENU_ENTRIES_H_
