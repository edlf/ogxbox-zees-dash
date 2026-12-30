#include "file_actions.h"
#include "archive_jobs.h"
#include "file_jobs.h"
#include "fatx_names.h"
#include "file_names.h"
#include "file_task_runner.h"
#include "path_utils.h"
#include "size_task.h"
#include "text_utils.h"
#include "xbe_edit.h"
#include "xbe_editing.h"
#include "xbe_file.h"
#include "translation.h"

// What happens to what is there already
struct ReplaceQuestion
{
    const char *title;
    const char *consequence;
    const char *ok_label;
};
static const ReplaceQuestion REPLACE_AND_MERGE = {"Replace", "Files with the same names are replaced, folders are merged.", "Replace"};
static const ReplaceQuestion KEEP_COPIED = {"Copy what's missing", "Files with the same name and size stay as they are, others are copied again.", "Copy"};

static std::string describe_items(const std::vector<std::string> &names)
{
    return (names.size() == 1) ? names[0] : FormatText(Translated("%d items"), (int)names.size());
}

FileActions::FileActions(const FileManagerParts &parts) : m_dialogs(parts.tools.dialogs), m_keyboard(parts.keyboard)
{
}

void FileActions::TellFileError(const std::string &name)
{
    m_dialogs.TellError(name + ": " + DescribeFileError(GetLastError()));
}

bool FileActions::TellResult(const FileTask &task)
{
    if (!task.Error().empty())
    {
        m_dialogs.TellError(task.Error());
    }
    return !task.IsCancelled();
}

bool FileActions::RunJob(SkippingTask &job, const std::string &title)
{
    RunSkippingTask(m_dialogs, job, title);
    return TellResult(job);
}

bool FileActions::RunTask(FileTask &task, const std::string &title)
{
    RunFileTask(m_dialogs, task, title);
    TellResult(task);
    return task.Error().empty();
}

bool FileActions::ConfirmReplacing(const std::vector<std::string> &sources, const std::string &folder, const ReplaceQuestion &question)
{
    const std::vector<std::string> names = IsUsbPath(folder) ? sources : MakeFatxNames(sources);
    int existing = 0;
    for (size_t i = 0; i < names.size(); i++)
    {
        const std::string target = JoinPath(folder, names[i]);
        existing += (FileExists(target) || FolderExists(target)) ? 1 : 0;
    }
    if (existing == 0)
    {
        return true;
    }
    const std::string what =
        (names.size() == 1) ? Say("%1 already exists", names[0]) : FormatText(Translated("%d of %d items already exist"), existing, (int)names.size());
    return m_dialogs.Ask(question.title, Say("%1 in %2. %3", what, ShownPath(folder), question.consequence), question.ok_label);
}

bool FileActions::Copy(const FilePane &pane, const std::string &folder)
{
    const std::vector<std::string> names = pane.ChosenNames();
    if (!ConfirmReplacing(names, folder, REPLACE_AND_MERGE))
    {
        return false;
    }
    if (pane.IsInArchive())
    {
        UnpackJob job(pane.ChosenInArchive(), folder);
        return RunJob(job, Say("Unpacking %1", describe_items(names)));
    }
    FileJob job(FileJob::COPY, pane.ChosenPaths(), folder);
    return RunJob(job, Say("Copying %1", describe_items(names)));
}

bool FileActions::CopyMissing(const FilePane &pane, const std::string &folder)
{
    const std::vector<std::string> names = pane.ChosenNames();
    if (!ConfirmReplacing(names, folder, KEEP_COPIED))
    {
        return false;
    }
    FileJob job(FileJob::COPY, pane.ChosenPaths(), folder);
    job.SkipCopied();
    return RunJob(job, Say("Copying %1", describe_items(names)));
}

bool FileActions::Move(const FilePane &pane, const std::string &folder)
{
    const std::vector<std::string> names = pane.ChosenNames();
    if (!ConfirmReplacing(names, folder, REPLACE_AND_MERGE))
    {
        return false;
    }
    FileJob job(FileJob::MOVE, pane.ChosenPaths(), folder);
    return RunJob(job, Say("Moving %1", describe_items(names)));
}

bool FileActions::ReadArchive(const std::string &path, std::vector<ArchiveEntry> &entries)
{
    ArchiveListJob job(path);
    const bool read = RunTask(job, Say("Opening %1", FileNameOf(path)));
    entries = job.Entries();
    return read && !job.IsCancelled();
}

bool FileActions::Unpack(const FilePane &pane, const std::string &folder)
{
    const std::string archive = pane.SelectedPath();
    std::vector<ArchiveEntry> entries;
    if (!ReadArchive(archive, entries))
    {
        return false;
    }
    const std::vector<ArchiveEntry> top = ListArchiveFolder(entries, "");
    std::vector<std::string> names;
    for (size_t i = 0; i < top.size(); i++)
    {
        names.push_back(top[i].path);
    }
    if (!ConfirmReplacing(names, folder, REPLACE_AND_MERGE))
    {
        return false;
    }
    const ArchiveSelection everything = {archive, "", std::vector<std::string>()};
    UnpackJob job(everything, folder);
    return RunJob(job, Say("Unpacking %1", FileNameOf(archive)));
}

// Without the extension: the only item's name, or the folder's
static std::string suggest_zip_name(const FilePane &pane)
{
    const std::vector<std::string> names = pane.ChosenNames();
    if (names.size() > 1)
    {
        return IsDriveRoot(pane.Folder()) ? Translated("Files") : FileNameOf(pane.Folder());
    }
    const std::string extension = ExtensionOf(names[0]);
    const bool is_file = !FolderExists(JoinPath(pane.Folder(), names[0]));
    return (is_file && !extension.empty()) ? names[0].substr(0, names[0].size() - extension.size() - 1) : names[0];
}

static bool has_path(const std::vector<std::string> &paths, const std::string &path)
{
    for (size_t i = 0; i < paths.size(); i++)
    {
        if (EqualsIgnoreCase(paths[i], path))
        {
            return true;
        }
    }
    return false;
}

bool FileActions::Zip(const FilePane &pane, const std::string &folder)
{
    const std::vector<std::string> names = pane.ChosenNames();
    std::string name = suggest_zip_name(pane) + ".zip";
    if (!AskName("Name of the zip", folder, name))
    {
        return false;
    }
    if (ExtensionOf(name) != "zip")
    {
        name += ".zip";
    }
    const std::string zip = JoinPath(folder, name);
    if (FolderExists(zip) || !WhyNotStorable(zip, 0).empty())
    {
        m_dialogs.TellError(Say("%1 can't be the name of the zip.", name));
        return false;
    }
    const std::vector<std::string> sources = pane.ChosenPaths();
    if (has_path(sources, zip))
    {
        m_dialogs.TellError(Say("%1 can't be put into itself. Give the zip another name.", name));
        return false;
    }
    if (FileExists(zip) && !m_dialogs.Ask("Replace", Say("%1 already exists. Replace it?", name), "Replace"))
    {
        return false;
    }
    ZipJob job(sources, zip);
    return RunJob(job, Say("Zipping %1", describe_items(names)));
}

bool FileActions::Delete(const FilePane &pane)
{
    const std::string what = describe_items(pane.ChosenNames());
    if (!m_dialogs.Ask("Delete", Say("Delete %1 from %2? This can't be undone.", what, ShownPath(pane.Folder())), "Delete"))
    {
        return false;
    }
    FileJob job(FileJob::REMOVE, pane.ChosenPaths(), "");
    return RunJob(job, Say("Deleting %1", what));
}

bool FileActions::AskName(const std::string &title, const std::string &folder, std::string &name)
{
    const KeyboardRequest request = {title, name, IsUsbPath(folder) ? FAT_NAME_MAX : FATX_NAME_MAX, false};
    while (m_keyboard.Run(request, name))
    {
        const std::string problem = WhyNotStorable(JoinPath(folder, name), 0);
        if (problem.empty())
        {
            return true;
        }
        m_dialogs.TellError(problem);
    }
    return false;
}

void FileActions::Rename(const FilePane &pane)
{
    const std::string old_name = pane.Selected().name;
    std::string name = old_name;
    if (AskName("Rename", pane.Folder(), name) && name != old_name && !RenameItem(JoinPath(pane.Folder(), old_name), JoinPath(pane.Folder(), name)))
    {
        TellFileError(old_name);
    }
}

void FileActions::CreateFolder(const FilePane &pane)
{
    std::string name;
    if (AskName("New folder", pane.Folder(), name) && !MakeFolder(JoinPath(pane.Folder(), name)))
    {
        TellFileError(name);
    }
}

std::string FileActions::CreateTextFile(const FilePane &pane)
{
    std::string name = "New.txt";
    if (!AskName("New text file", pane.Folder(), name))
    {
        return "";
    }
    const std::string path = JoinPath(pane.Folder(), name);
    if (FileExists(path) || FolderExists(path))
    {
        m_dialogs.TellError(Say("%1 already exists.", name));
        return "";
    }
    if (!WriteTextFile(path, ""))
    {
        TellFileError(name);
        return "";
    }
    return path;
}

static std::string describe_files(unsigned int count)
{
    return (count == 1) ? Translated("1 file") : FormatText(Translated("%u files"), count);
}

static std::string describe_folders(unsigned int count)
{
    return (count == 1) ? Translated("1 folder") : FormatText(Translated("%u folders"), count);
}

std::string FileActions::DescribeSize(const std::vector<std::string> &paths)
{
    SizeTask task(paths);
    m_dialogs.RunProgress(task, "Adding up the sizes");
    if (task.IsCancelled())
    {
        return "";
    }
    // The folder itself isn't in it. One that can't be read isn't counted.
    const bool counts_itself = paths.size() == 1 && task.FolderCount() > 0;
    const unsigned int folders = task.FolderCount() - (counts_itself ? 1 : 0);
    const std::string content = Say("%1 and %2", describe_files(task.FileCount()), describe_folders(folders));
    return Say("%1 in %2%3", FormatSize(task.Bytes()), content, task.HasReadAll() ? "" : Translated(", and what can't be read"));
}

static const FileEntry &entry_named(const FilePane &pane, const std::string &name)
{
    const std::vector<FileEntry> &entries = pane.Entries();
    size_t index = 0;
    while (index + 1 < entries.size() && entries[index].name != name)
    {
        index++;
    }
    return entries[index];
}

void FileActions::ShowProperties(const FilePane &pane)
{
    // Not what is marked in archives, their folders have no size
    const std::vector<std::string> names = pane.IsInArchive() ? std::vector<std::string>(1, pane.Selected().name) : pane.ChosenNames();
    const FileEntry &entry = entry_named(pane, names[0]);
    const bool is_one = names.size() == 1;
    std::string size = entry.is_folder ? Translated("Folder") : FormatSize(entry.size);
    if (!pane.IsInArchive() && (!is_one || entry.is_folder))
    {
        size = DescribeSize(pane.ChosenPaths());
    }
    if (size.empty())
    {
        return;
    }
    const std::string time = (is_one && entry.modified.dwHighDateTime != 0) ? Say("\nChanged %1", FormatFileTime(entry.modified)) : "";
    const std::string what = is_one ? JoinPath(pane.Place(), entry.name) : Say("%1 in %2", describe_items(names), pane.Place());
    m_dialogs.Tell("Properties", what + "\n" + size + time);
}

void FileActions::ChangeXbeTitle(const std::string &path)
{
    XbeInfo info;
    std::string title;
    if (!ReadXbeInfo(path, info))
    {
        m_dialogs.TellError(Say("%1 isn't an Xbox program.", FileNameOf(path)));
        return;
    }
    const KeyboardRequest request = {"Title in menus", info.title, XBE_TITLE_MAX, false};
    if (m_keyboard.Run(request, title) && title != info.title && !WriteXbeTitle(path, title))
    {
        TellFileError(FileNameOf(path));
    }
}
