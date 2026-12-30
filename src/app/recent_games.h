#ifndef RECENT_GAMES_H_
#define RECENT_GAMES_H_

#include "dash_config.h"
#include <vector>

// The last items started, newest first, in recent.json in the dashboard's folder
class RecentGames
{
  public:
    void Load();
    // Saved at once, since starting it ends the dashboard
    void Add(const MenuEntry &entry);
    // Those in folder that aren't there any more
    void ForgetDeleted(const std::string &folder);
    const std::vector<MenuEntry> &Entries() const
    {
        return m_entries;
    }

  private:
    void Save() const;

    std::vector<MenuEntry> m_entries;
};

#endif // RECENT_GAMES_H_
