#ifndef SAVE_COPY_H_
#define SAVE_COPY_H_

#include "file_jobs.h"
#include "save_library.h"
#include <string>
#include <vector>

// What copying a save to another location takes
struct SaveCopyPlan
{
    std::string source;      // The save's folder
    std::string game_folder; // The game's there
    std::string target;      // The save's there
    std::vector<std::string> shared_files; // The game's own that are missing there
    bool new_game;
    bool replaces;
    bool keeps_old; // There is room for both: the one it replaces stays until this one is whole
    unsigned int blocks;
    unsigned int old_blocks; // Of the save it replaces

    // Without the old one
    unsigned int ExtraBlocks() const
    {
        return blocks > old_blocks ? blocks - old_blocks : 0;
    }
};

SaveCopyPlan PlanSaveCopy(const SavedGame &game, const SavedItem &save, const SaveLocation &to);

// Copies or moves a save. If it fails or is cancelled, nothing half copied
// stays, and the original always does. So does the one it replaces, unless it
// had to be deleted first to make room.
class SaveCopyJob : public FileJob
{
  public:
    SaveCopyJob(const SaveCopyPlan &plan, bool move);
    void Run();
    // Too late to cancel it: it was copied or moved
    bool IsDone() const
    {
        return m_is_done;
    }

  private:
    bool MakeGameFolder();
    bool ReplaceOld();
    bool RemoveFolder(const std::string &folder);

    SaveCopyPlan m_plan;
    std::string m_copy; // Its folder while it's copied
    bool m_move;
    bool m_is_done;
};

#endif // SAVE_COPY_H_
