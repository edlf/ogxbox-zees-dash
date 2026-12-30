#include "file_commands.h"
#include "archive_jobs.h"
#include "file_task_runner.h"
#include "files.h"
#include "menu_action.h"
#include "path_utils.h"
#include "translation.h"

FileCommands::FileCommands(const FileCommandParts &parts) : m_dialogs(parts.dialogs), m_drives(parts.drives), m_formatter(parts.formatter)
{
}

ActionResult FileCommands::Run(const MenuEntry &item, bool in_batch)
{
    const MenuAction action = ParseMenuAction(item.action);
    const bool takes_one = action == ACTION_DELETE || action == ACTION_FORMAT;
    if (item.first_argument.empty() || (!takes_one && item.second_argument.empty()))
    {
        return ReportProblem(m_dialogs,
                             Say(takes_one ? "%1 needs an \"arg1\" in Config.json." : "%1 needs an \"arg1\" and an \"arg2\" in Config.json.", item.text));
    }
    return takes_one ? RunOnOne(item, in_batch) : RunOnTwo(item);
}

ActionResult FileCommands::RunOnOne(const MenuEntry &item, bool in_batch)
{
    if (ParseMenuAction(item.action) == ACTION_FORMAT)
    {
        return Format(item.first_argument);
    }
    const std::string path = ResolvePath(item.first_argument);
    const bool agreed = in_batch || m_dialogs.Ask("Delete", Say("Delete %1? This can't be undone.", ShownPath(path)), "Delete");
    return agreed ? Delete(path) : RESULT_DONE;
}

ActionResult FileCommands::RunOnTwo(const MenuEntry &item)
{
    const std::string source = ResolvePath(item.first_argument);
    const std::string target = ResolvePath(item.second_argument);
    switch (ParseMenuAction(item.action))
    {
    case ACTION_RENAME:
        return Rename(source, target);
    case ACTION_ZIP:
        return Zip(source, target);
    case ACTION_UNPACK:
        return Unpack(source, target);
    case ACTION_MOVE:
        return CopyOrMove(FileJob::MOVE, source, target);
    default:
        return CopyOrMove(FileJob::COPY, source, target);
    }
}

std::string FileCommands::ResolvePath(const std::string &argument) const
{
    const std::string path = NormalizePath(argument);
    return m_drives.DisplayPath(IsAbsolutePath(path) ? path : JoinPath(HOME_FOLDER, path));
}

ActionResult FileCommands::RunJob(SkippingTask &job, const std::string &title)
{
    RunSkippingTask(m_dialogs, job, title);
    return job.IsCancelled() ? RESULT_FAILED : ReportProblem(m_dialogs, job.Error());
}

// Into target if it's a folder, otherwise target is the new name
ActionResult FileCommands::CopyOrMove(FileJob::Kind kind, const std::string &source, const std::string &target)
{
    const bool into_folder = FolderExists(target);
    FileJob job(kind, std::vector<std::string>(1, source), into_folder ? target : ParentPath(target));
    if (!into_folder)
    {
        job.SetTargetNames(std::vector<std::string>(1, FileNameOf(target)));
    }
    return RunJob(job, Say(kind == FileJob::COPY ? "Copying %1" : "Moving %1", FileNameOf(source)));
}

ActionResult FileCommands::Rename(const std::string &source, const std::string &target)
{
    const bool renamed = RenameItem(source, target);
    return ReportProblem(m_dialogs, renamed ? "" : ShownPath(source) + ": " + DescribeFileError(GetLastError()));
}

ActionResult FileCommands::Delete(const std::string &path)
{
    if (IsDriveRoot(path) || IsSameOrInside(m_drives.DisplayPath(HOME_FOLDER), path))
    {
        return ReportProblem(m_dialogs, Say("%1 can't be deleted: it's a whole drive, or holds the dashboard.", ShownPath(path)));
    }
    FileJob job(FileJob::REMOVE, std::vector<std::string>(1, path), "");
    return RunJob(job, Say("Deleting %1", FileNameOf(path)));
}

ActionResult FileCommands::Zip(const std::string &source, const std::string &zip)
{
    const std::string problem = FolderExists(zip) ? Translated("It's a folder, not the name of a zip.") : WhyNotStorable(zip, 0);
    if (!problem.empty())
    {
        return ReportProblem(m_dialogs, ShownPath(zip) + ": " + problem);
    }
    ZipJob job(std::vector<std::string>(1, source), zip);
    return RunJob(job, Say("Zipping %1", FileNameOf(source)));
}

ActionResult FileCommands::Unpack(const std::string &archive, const std::string &folder)
{
    const ArchiveSelection everything = {archive, "", std::vector<std::string>()};
    UnpackJob job(everything, folder);
    return RunJob(job, Say("Unpacking %1", FileNameOf(archive)));
}

// Asks in a batch too: nothing brings a drive back
ActionResult FileCommands::Format(const std::string &drive)
{
    const char letter = ParseDrive(drive);
    if (letter == 0)
    {
        return ReportProblem(m_dialogs, Say("There is no drive \"%1\" to format.", drive));
    }
    const std::string problem = m_formatter.WhyNot(letter);
    if (!problem.empty())
    {
        return ReportProblem(m_dialogs, problem);
    }
    FormatKind kind;
    if (!m_formatter.Ask(letter, kind))
    {
        return RESULT_DECLINED;
    }
    return m_formatter.Format(letter, kind) ? RESULT_DONE : RESULT_FAILED;
}
