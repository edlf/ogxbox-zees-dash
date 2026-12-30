#include "game_library.h"
#include "files.h"
#include "path_utils.h"
#include "text_utils.h"
#include "xbe_file.h"

bool GameLibrary::HasAll(const MenuEntry &list) const
{
    for (size_t i = 0; i < list.game_folders.size(); i++)
    {
        if (m_folders.find(list.game_folders[i]) == m_folders.end())
        {
            return false;
        }
    }
    return true;
}

static bool has_action(const std::vector<MenuEntry> &entries, const std::string &action)
{
    for (size_t i = 0; i < entries.size(); i++)
    {
        if (EqualsIgnoreCase(NormalizePath(entries[i].action), action))
        {
            return true;
        }
    }
    return false;
}

std::vector<MenuEntry> GameLibrary::Entries(const MenuEntry &list) const
{
    // An item written in the config wins over the same xbe found in a folder
    std::vector<MenuEntry> entries = list.entries;
    for (size_t i = 0; i < list.game_folders.size(); i++)
    {
        const std::map<std::string, std::vector<MenuEntry>>::const_iterator found = m_folders.find(list.game_folders[i]);
        if (found == m_folders.end())
        {
            continue;
        }
        for (size_t game = 0; game < found->second.size(); game++)
        {
            if (!has_action(entries, found->second[game].action))
            {
                entries.push_back(found->second[game]);
                entries.back().is_protected = list.is_protected;
            }
        }
    }
    if (list.IsShownSorted())
    {
        SortMenuEntries(entries);
    }
    return entries;
}

bool GameLibrary::IsFound(const MenuEntry &list, const std::string &action) const
{
    for (size_t i = 0; i < list.game_folders.size(); i++)
    {
        const std::map<std::string, std::vector<MenuEntry>>::const_iterator found = m_folders.find(list.game_folders[i]);
        if (found != m_folders.end() && has_action(found->second, NormalizePath(action)))
        {
            return true;
        }
    }
    return false;
}

void GameLibrary::Forget()
{
    m_folders.clear();
}

GameScan::GameScan(GameLibrary &library, const MenuEntry &list) : m_library(library), m_folders(list.game_folders)
{
}

void GameScan::Run()
{
    for (size_t i = 0; i < m_folders.size() && !IsCancelled(); i++)
    {
        const std::string &folder = m_folders[i];
        if (m_library.m_folders.find(folder) == m_library.m_folders.end())
        {
            const std::vector<MenuEntry> games = ScanFolder(folder);
            // Half a folder isn't kept, so it's read again next time
            if (!IsCancelled())
            {
                m_library.m_folders[folder] = games;
            }
        }
    }
}

std::vector<MenuEntry> GameScan::ScanFolder(const std::string &folder)
{
    std::vector<MenuEntry> games;
    std::vector<FileEntry> files;
    SetStatus(folder);
    SetPercent(0);
    AddGame(folder, games);
    ListFolder(folder, files);
    for (size_t i = 0; i < files.size() && !IsCancelled(); i++)
    {
        if (files[i].is_folder)
        {
            AddGame(JoinPath(folder, files[i].name), games);
        }
        SetPercent((int)((i + 1) * 100 / files.size()));
    }
    return games;
}

void GameScan::AddGame(const std::string &folder, std::vector<MenuEntry> &games)
{
    MenuEntry game;
    game.action = JoinPath(folder, "default.xbe");
    XbeInfo info;
    if (ReadXbeInfo(game.action, info))
    {
        const std::string title = Trim(info.title);
        game.text = title.empty() ? FileNameOf(folder) : title;
        games.push_back(game);
    }
}
