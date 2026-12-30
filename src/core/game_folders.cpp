#include "game_folders.h"
#include "path_utils.h"
#include "text_utils.h"

static void collect_game_folders(const MenuEntry &list, std::vector<std::string> &folders)
{
    folders.insert(folders.end(), list.game_folders.begin(), list.game_folders.end());
    for (size_t i = 0; i < list.entries.size(); i++)
    {
        collect_game_folders(list.entries[i], folders);
    }
}

std::string DeletableGameFolder(const MenuEntry &menu, const std::string &xbe, const std::string &dashboard_folder)
{
    const std::string path = NormalizePath(xbe);
    const std::string folder = ParentPath(path);
    if (!EqualsIgnoreCase(FileNameOf(path), "default.xbe") || !IsAbsolutePath(path) || IsDriveRoot(folder) || IsSameOrInside(dashboard_folder, folder))
    {
        return "";
    }

    std::vector<std::string> game_folders;
    collect_game_folders(menu, game_folders);
    bool in_game_folder = false;
    for (size_t i = 0; i < game_folders.size(); i++)
    {
        if (IsSameOrInside(game_folders[i], folder))
        {
            return "";
        }
        in_game_folder = in_game_folder || EqualsIgnoreCase(game_folders[i], ParentPath(folder));
    }
    return in_game_folder ? folder : "";
}
