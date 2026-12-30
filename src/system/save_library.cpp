#include "save_library.h"
#include "files.h"
#include "path_utils.h"
#include "save_meta.h"
#include "text_utils.h"
#include "translation.h"
#include <algorithm>

static const size_t META_FILE_MAX = 64 * 1024;
static const size_t SAVE_FOLDER_NAME_MAX = 15;
static const char DOWNLOADS_FOLDER[] = "$C";

std::string SaveLocation::Phrase() const
{
    return IsHardDisk() ? Translated("the hard disk") : name;
}

std::string SaveLocation::GamesFolder() const
{
    return IsHardDisk() ? "E:\\UDATA" : std::string(1, letter) + ":\\";
}

std::string SaveLocation::DataFolder() const
{
    return IsHardDisk() ? "E:\\TDATA" : "";
}

static std::string read_meta(const std::string &folder, const char *file, const char *key)
{
    std::string data;
    return ReadTextFile(JoinPath(folder, file), META_FILE_MAX, data) ? ReadMetaValue(data, key) : "";
}

static void keep_newest(FILETIME &newest, const FILETIME &time)
{
    if (CompareFileTime(&time, &newest) > 0)
    {
        newest = time;
    }
}

unsigned int MeasureSaveFolder(const std::string &folder, FILETIME &newest)
{
    std::vector<FileEntry> entries;
    unsigned int blocks = 1;
    ListFolder(folder, entries);
    for (size_t i = 0; i < entries.size(); i++)
    {
        if (entries[i].is_folder)
        {
            blocks += MeasureSaveFolder(JoinPath(folder, entries[i].name), newest);
        }
        else
        {
            keep_newest(newest, entries[i].modified);
            blocks += FileBlocks(entries[i].size);
        }
    }
    return blocks;
}

static bool newest_first(const SavedItem &a, const SavedItem &b)
{
    return CompareFileTime(&a.changed, &b.changed) > 0;
}

static bool by_name(const SavedGame &a, const SavedGame &b)
{
    return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
}

static SavedItem read_item(const std::string &folder, const char *meta_file)
{
    SavedItem item;
    item.name = read_meta(folder, meta_file, "Name");
    item.can_copy = !item.name.empty();
    if (item.name.empty())
    {
        item.name = FileNameOf(folder);
    }
    item.folder = folder;
    item.changed.dwLowDateTime = 0;
    item.changed.dwHighDateTime = 0;
    item.blocks = MeasureSaveFolder(folder, item.changed);
    item.is_download = false;
    return item;
}

SaveScan::SaveScan(const SaveLocation &location) : m_location(location)
{
}

void SaveScan::Run()
{
    const std::vector<std::string> titles = ListTitles();
    for (size_t i = 0; i < titles.size() && !IsCancelled(); i++)
    {
        m_games.push_back(ReadGame(titles[i]));
        SetStatus(m_games.back().name);
        SetPercent((int)((i + 1) * 100 / titles.size()));
    }
    std::sort(m_games.begin(), m_games.end(), by_name);
}

static bool has_title(const std::vector<std::string> &titles, const std::string &title)
{
    for (size_t i = 0; i < titles.size(); i++)
    {
        if (EqualsIgnoreCase(titles[i], title))
        {
            return true;
        }
    }
    return false;
}

// Those with a folder of saves, then those that only have downloads
std::vector<std::string> SaveScan::ListTitles() const
{
    std::vector<std::string> titles;
    std::vector<FileEntry> entries;
    ListFolder(m_location.GamesFolder(), entries);
    for (size_t i = 0; i < entries.size(); i++)
    {
        if (entries[i].is_folder && IsTitleFolder(entries[i].name))
        {
            titles.push_back(entries[i].name);
        }
    }
    entries.clear();
    if (!m_location.DataFolder().empty())
    {
        ListFolder(m_location.DataFolder(), entries);
    }
    for (size_t i = 0; i < entries.size(); i++)
    {
        const std::string &name = entries[i].name;
        if (entries[i].is_folder && IsTitleFolder(name) && !has_title(titles, name) &&
            FolderExists(JoinPath(JoinPath(m_location.DataFolder(), name), DOWNLOADS_FOLDER)))
        {
            titles.push_back(name);
        }
    }
    return titles;
}

SavedGame SaveScan::ReadGame(const std::string &title_id) const
{
    SavedGame game;
    game.title_id = title_id;
    game.folder = JoinPath(m_location.GamesFolder(), title_id);
    game.data_folder = m_location.DataFolder().empty() ? "" : JoinPath(m_location.DataFolder(), title_id);
    game.name = read_meta(game.folder, "TitleMeta.xbx", "TitleName");
    if (game.name.empty() && !game.data_folder.empty())
    {
        game.name = read_meta(game.data_folder, "TitleMeta.xbx", "TitleName");
    }
    const bool named = !game.name.empty();
    if (!named)
    {
        game.name = Say("Unknown title %1", title_id);
    }
    game.picture = JoinPath(game.folder, "TitleImage.xbx");

    FILETIME unused = {0, 0};
    game.blocks = FolderExists(game.folder) ? MeasureSaveFolder(game.folder, unused) : 0;
    ReadSaves(game, named);
    if (!game.data_folder.empty() && FolderExists(game.data_folder))
    {
        game.blocks += MeasureSaveFolder(game.data_folder, unused);
        ReadDownloads(game);
    }
    return game;
}

void SaveScan::ReadSaves(SavedGame &game, bool can_copy)
{
    std::vector<FileEntry> entries;
    ListFolder(game.folder, entries);
    for (size_t i = 0; i < entries.size(); i++)
    {
        if (!entries[i].is_folder || entries[i].name.size() > SAVE_FOLDER_NAME_MAX)
        {
            continue;
        }
        SavedItem save = read_item(JoinPath(game.folder, entries[i].name), "SaveMeta.xbx");
        const std::string forbidden = read_meta(save.folder, "SaveMeta.xbx", "NoCopy");
        save.can_copy = save.can_copy && can_copy && (forbidden.empty() || forbidden == "0");
        save.picture = JoinPath(save.folder, "SaveImage.xbx");
        if (!FileExists(save.picture))
        {
            save.picture = JoinPath(game.folder, "SaveImage.xbx");
        }
        game.items.push_back(save);
    }
    std::sort(game.items.begin(), game.items.end(), newest_first);
}

void SaveScan::ReadDownloads(SavedGame &game)
{
    const std::string folder = JoinPath(game.data_folder, DOWNLOADS_FOLDER);
    std::vector<FileEntry> entries;
    ListFolder(folder, entries);
    for (size_t i = 0; i < entries.size(); i++)
    {
        const std::string path = JoinPath(folder, entries[i].name);
        if (entries[i].is_folder && FileExists(JoinPath(path, "ContentMeta.xbx")))
        {
            SavedItem download = read_item(path, "ContentMeta.xbx");
            download.is_download = true;
            download.can_copy = false;
            download.picture = game.picture;
            game.items.push_back(download);
        }
    }
}
