#include "recent_games.h"
#include "drives.h"
#include "file_names.h"
#include "files.h"
#include "json_document.h"
#include "path_utils.h"
#include "text_utils.h"

static const size_t RECENT_MAX = 10;
static const size_t RECENT_FILE_MAX_SIZE = 64 * 1024;

static std::string recent_file()
{
    return JoinPath(HOME_FOLDER, "recent.json");
}

static std::string text_of(const JsonValue &item, const char *name)
{
    bool exact;
    return Utf8ToLatin1(item.Get(name).AsText(), exact);
}

static JsonValue to_text(const std::string &text)
{
    return JsonValue::Text(Latin1ToUtf8(text));
}

void RecentGames::Load()
{
    std::string text;
    JsonValue list;
    ParseError error;
    m_entries.clear();
    if (!ReadTextFile(recent_file(), RECENT_FILE_MAX_SIZE, text) || !ParseJson(text, list, error))
    {
        return;
    }
    const std::vector<JsonValue> &items = list.Values();
    for (size_t i = 0; i < items.size() && m_entries.size() < RECENT_MAX; i++)
    {
        MenuEntry entry;
        entry.text = text_of(items[i], "text");
        entry.action = text_of(items[i], "action");
        entry.icon = text_of(items[i], "icon");
        entry.preview = text_of(items[i], "preview");
        entry.first_argument = text_of(items[i], "arg1");
        TvMode mode;
        entry.tv_standard = ParseTvMode(text_of(items[i], "tvMode"), "", mode) ? mode.standard : STANDARD_UNKNOWN;
        if (!entry.action.empty())
        {
            m_entries.push_back(entry);
        }
    }
}

void RecentGames::Add(const MenuEntry &entry)
{
    for (size_t i = 0; i < m_entries.size(); i++)
    {
        if (EqualsIgnoreCase(m_entries[i].action, entry.action) && EqualsIgnoreCase(m_entries[i].first_argument, entry.first_argument))
        {
            m_entries.erase(m_entries.begin() + i);
            break;
        }
    }
    m_entries.insert(m_entries.begin(), entry);
    m_entries.front().in_config = false;
    if (m_entries.size() > RECENT_MAX)
    {
        m_entries.resize(RECENT_MAX);
    }
    Save();
}

void RecentGames::ForgetDeleted(const std::string &folder)
{
    std::vector<MenuEntry> kept;
    for (size_t i = 0; i < m_entries.size(); i++)
    {
        const std::string path = NormalizePath(m_entries[i].action);
        if (!IsSameOrInside(path, folder) || FileExists(path))
        {
            kept.push_back(m_entries[i]);
        }
    }
    if (kept.size() != m_entries.size())
    {
        m_entries.swap(kept);
        Save();
    }
}

void RecentGames::Save() const
{
    JsonValue list = JsonValue::Array();
    for (size_t i = 0; i < m_entries.size(); i++)
    {
        JsonValue item = JsonValue::Object();
        item.Set("text", to_text(m_entries[i].text));
        item.Set("action", to_text(m_entries[i].action));
        item.Set("icon", to_text(m_entries[i].icon));
        item.Set("preview", to_text(m_entries[i].preview));
        item.Set("arg1", to_text(m_entries[i].first_argument));
        item.Set("tvMode", to_text(TvStandardName(m_entries[i].tv_standard)));
        list.Add(item);
    }
    // From a disc it can't be saved, which is no reason not to start the game
    WriteTextFile(recent_file(), WriteJson(list));
}
