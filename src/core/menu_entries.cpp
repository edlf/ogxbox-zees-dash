#include "menu_entries.h"
#include "config_text.h"
#include "path_utils.h"
#include "text_utils.h"
#include <algorithm>

bool HasSameSettings(const MenuEntry &a, const MenuEntry &b)
{
    return a.is_list == b.is_list && a.text == b.text && a.icon == b.icon && a.preview == b.preview && a.password == b.password && a.action == b.action &&
           a.first_argument == b.first_argument && a.second_argument == b.second_argument && a.tv_standard == b.tv_standard && a.sorted == b.sorted &&
           a.batch == b.batch && a.game_folders == b.game_folders;
}

static bool less_by_text(const MenuEntry &a, const MenuEntry &b)
{
    return ToLower(a.text) < ToLower(b.text);
}

void SortMenuEntries(std::vector<MenuEntry> &entries)
{
    std::stable_sort(entries.begin(), entries.end(), less_by_text);
}

static MenuEntry read_menu_entry(const JsonValue &node, const std::vector<int> &place, bool is_protected);

// A single entry can be there without the [ ]
static JsonValue items_as_array(const JsonValue &items)
{
    JsonValue list = JsonValue::Array();
    if (items.IsObject())
    {
        list.Add(items);
    }
    return items.IsArray() ? items : list;
}

static std::vector<MenuEntry> read_items(const JsonValue &items, const MenuEntry &list)
{
    std::vector<MenuEntry> entries;
    std::vector<int> place = list.place;
    place.push_back(0);
    for (size_t i = 0; i < items.Values().size(); i++)
    {
        place[place.size() - 1] = (int)i;
        entries.push_back(read_menu_entry(items.Values()[i], place, list.is_protected));
    }
    return entries;
}

static void read_list(const JsonValue &node, MenuEntry &list)
{
    list.is_list = true;
    list.batch = node.Get("batch").AsBool(false);
    list.sorted = node.Get("sort").AsBool(true);

    const std::vector<JsonValue> &paths = node.Get("paths").Values();
    for (size_t i = 0; i < paths.size(); i++)
    {
        const std::string path = ReadConfigText(paths[i]);
        if (!path.empty())
        {
            list.game_folders.push_back(NormalizePath(path));
        }
    }
    list.entries = read_items(items_as_array(node.Get("items")), list);
    if (list.IsShownSorted())
    {
        SortMenuEntries(list.entries);
    }
}

static MenuEntry read_menu_entry(const JsonValue &node, const std::vector<int> &place, bool is_protected)
{
    MenuEntry entry;
    entry.in_config = true;
    entry.place = place;
    entry.text = ReadConfigText(node, "text");
    entry.icon = ReadConfigText(node, "icon");
    entry.preview = ReadConfigText(node, "preview");
    entry.password = ReadConfigText(node, "password");
    entry.is_protected = is_protected || !entry.password.empty();
    if (node.Has("items") || node.Has("paths"))
    {
        read_list(node, entry);
        return entry;
    }
    entry.action = Trim(ReadConfigText(node, "action"));
    entry.first_argument = ReadConfigText(node, "arg1");
    entry.second_argument = ReadConfigText(node, "arg2");
    TvMode mode;
    entry.tv_standard = ParseTvMode(ReadConfigText(node, "tvMode"), "", mode) ? mode.standard : STANDARD_UNKNOWN;
    return entry;
}

MenuEntry ReadMenuEntries(const JsonValue &menu)
{
    MenuEntry list;
    list.is_list = true;
    list.in_config = true;
    list.sorted = false;
    list.entries = read_items(menu, list);
    return list;
}

const MenuEntry &FindMenuList(const MenuEntry &menu, const std::vector<int> &place)
{
    const MenuEntry *list = &menu;
    for (size_t depth = 0; depth < place.size(); depth++)
    {
        const std::vector<MenuEntry> &entries = list->entries;
        size_t i = 0;
        while (i + 1 < entries.size() && entries[i].place[depth] != place[depth])
        {
            i++;
        }
        list = &entries[i];
    }
    return *list;
}

JsonValue &FindMenuNode(JsonValue &menu, const std::vector<int> &place)
{
    const std::vector<int> list(place.begin(), place.end() - 1);
    return ItemsOfMenuList(menu, list).At(place.back());
}

JsonValue &ItemsOfMenuList(JsonValue &menu, const std::vector<int> &place)
{
    JsonValue *items = &menu;
    for (size_t depth = 0; depth < place.size(); depth++)
    {
        JsonValue &list = items->At(place[depth]);
        if (!list.Get("items").IsArray())
        {
            list.Set("items", items_as_array(list.Get("items")));
        }
        items = &list.ArrayAt("items");
    }
    return *items;
}

static void write_text(JsonValue &node, const char *name, const std::string &text)
{
    if (Trim(text).empty())
    {
        node.Remove(name);
    }
    else if (Trim(ReadConfigText(node, name)) != Trim(text))
    {
        node.Set(name, MakeConfigText(text));
    }
}

static void write_switch(JsonValue &node, const char *name, bool on, bool usual)
{
    if (node.Get(name).AsBool(usual) != on)
    {
        node.Set(name, JsonValue::Bool(on));
    }
}

// Folders that were there keep how they were typed
static JsonValue make_paths(const JsonValue &old, const std::vector<std::string> &folders)
{
    JsonValue paths = JsonValue::Array();
    for (size_t i = 0; i < folders.size(); i++)
    {
        JsonValue path = MakeConfigText(ConfigPath(folders[i]));
        for (size_t j = 0; j < old.Values().size(); j++)
        {
            path = (NormalizePath(ReadConfigText(old.Values()[j])) == folders[i]) ? old.Values()[j] : path;
        }
        paths.Add(path);
    }
    return paths;
}

void WriteMenuEntry(const MenuEntry &entry, JsonValue &node)
{
    write_text(node, "text", entry.text);
    write_text(node, "icon", entry.icon);
    write_text(node, "preview", entry.preview);
    write_text(node, "password", entry.password);
    if (!entry.is_list)
    {
        write_text(node, "action", entry.action);
        write_text(node, "arg1", entry.first_argument);
        write_text(node, "arg2", entry.second_argument);
        write_text(node, "tvMode", TvStandardName(entry.tv_standard));
        return;
    }
    write_switch(node, "batch", entry.batch, false);
    if (!entry.batch)
    {
        write_switch(node, "sort", entry.sorted, true);
    }
    if (node.Has("paths") || !entry.game_folders.empty())
    {
        node.Set("paths", make_paths(node.Get("paths"), entry.game_folders));
    }
    if (!node.Has("items") && !node.Has("paths"))
    {
        node.Set("items", JsonValue::Array());
    }
}
