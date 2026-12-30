#ifndef GAME_LIBRARY_H_
#define GAME_LIBRARY_H_

#include "dash_config.h"
#include "progress_task.h"
#include <map>
#include <string>
#include <vector>

// The games in the lists' folders: each folder's own default.xbe and those of
// the folders in it, named by the xbe's title. Read once until Forget().
class GameLibrary
{
  public:
    bool HasAll(const MenuEntry &list) const;
    // The list's own entries and its folders' games
    std::vector<MenuEntry> Entries(const MenuEntry &list) const;
    // Whether one of the list's folders has the program
    bool IsFound(const MenuEntry &list, const std::string &action) const;
    void Forget();

  private:
    friend class GameScan;
    std::map<std::string, std::vector<MenuEntry>> m_folders;
};

// Reads the folders of a list the library doesn't have yet. The library must
// not be used until it's done.
class GameScan : public ProgressTask
{
  public:
    GameScan(GameLibrary &library, const MenuEntry &list);
    void Run();

  private:
    std::vector<MenuEntry> ScanFolder(const std::string &folder);
    static void AddGame(const std::string &folder, std::vector<MenuEntry> &games);

    GameLibrary &m_library;
    std::vector<std::string> m_folders;
};

#endif // GAME_LIBRARY_H_
