#include "save_copy.h"
#include "files.h"
#include "path_utils.h"
#include "save_meta.h"

static std::vector<std::string> plan_sources(const SaveCopyPlan &plan)
{
    std::vector<std::string> sources = plan.shared_files;
    sources.push_back(plan.source);
    return sources;
}

SaveCopyPlan PlanSaveCopy(const SavedGame &game, const SavedItem &save, const SaveLocation &to)
{
    static const char *const shared[] = {"TitleMeta.xbx", "TitleImage.xbx", "SaveImage.xbx"};
    SaveCopyPlan plan;
    plan.source = save.folder;
    plan.game_folder = JoinPath(to.GamesFolder(), game.title_id);
    plan.target = JoinPath(plan.game_folder, FileNameOf(save.folder));
    plan.new_game = !FolderExists(plan.game_folder);
    plan.replaces = FolderExists(plan.target);
    plan.keeps_old = false;
    plan.blocks = save.blocks + (plan.new_game ? 1 : 0);

    std::vector<FileEntry> files;
    ListFolder(game.folder, files);
    for (size_t i = 0; i < files.size(); i++)
    {
        for (int name = 0; name < (int)(sizeof(shared) / sizeof(shared[0])); name++)
        {
            if (!files[i].is_folder && _stricmp(files[i].name.c_str(), shared[name]) == 0 && !FileExists(JoinPath(plan.game_folder, files[i].name)))
            {
                plan.shared_files.push_back(JoinPath(game.folder, files[i].name));
                plan.blocks += FileBlocks(files[i].size);
            }
        }
    }
    FILETIME unused = {0, 0};
    plan.old_blocks = plan.replaces ? MeasureSaveFolder(plan.target, unused) : 0;
    return plan;
}

static std::string copy_folder(const SaveCopyPlan &plan)
{
    return plan.keeps_old ? plan.target + "~" : plan.target;
}

SaveCopyJob::SaveCopyJob(const SaveCopyPlan &plan, bool move)
    : FileJob(COPY, plan_sources(plan), plan.game_folder), m_plan(plan), m_copy(copy_folder(plan)), m_move(move), m_is_done(false)
{
    std::vector<std::string> names;
    for (size_t i = 0; i < plan.shared_files.size(); i++)
    {
        names.push_back(FileNameOf(plan.shared_files[i]));
    }
    names.push_back(FileNameOf(m_copy));
    SetTargetNames(names);
}

bool SaveCopyJob::RemoveFolder(const std::string &folder)
{
    FileJob job(REMOVE, std::vector<std::string>(1, folder), "");
    job.Run();
    if (!job.Error().empty())
    {
        SetError(job.Error());
    }
    return job.Error().empty();
}

bool SaveCopyJob::MakeGameFolder()
{
    // UDATA itself may be missing on a new disk
    CreateDirectory(ParentPath(m_plan.game_folder).c_str(), NULL);
    return CreateDirectory(m_plan.game_folder.c_str(), NULL) || Fail(m_plan.game_folder, GetLastError());
}

bool SaveCopyJob::ReplaceOld()
{
    return RemoveFolder(m_plan.target) && (RenameItem(m_copy, m_plan.target) || Fail(m_plan.target, GetLastError()));
}

void SaveCopyJob::Run()
{
    // The one it replaces, or what was left when a memory unit was taken out
    if (FolderExists(m_copy) && !RemoveFolder(m_copy))
    {
        return;
    }
    if (m_plan.new_game && !MakeGameFolder())
    {
        return;
    }
    FileJob::Run();
    if (IsCancelled() || !Error().empty())
    {
        const std::string &unfinished = m_plan.new_game ? m_plan.game_folder : m_copy;
        const std::string error = Error();
        if (FolderExists(unfinished))
        {
            RemoveFolder(unfinished);
        }
        SetError(error);
        return;
    }
    m_is_done = (!m_plan.keeps_old || ReplaceOld()) && (!m_move || RemoveFolder(m_plan.source));
}
