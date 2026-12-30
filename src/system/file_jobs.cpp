#include "file_jobs.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"

static const size_t COPY_BUFFER_SIZE = 256 * 1024;

static bool is_same_drive(const std::string &a, const std::string &b)
{
    return EqualsIgnoreCase(a.substr(0, 1), b.substr(0, 1));
}

FileJob::FileJob(Kind kind, const std::vector<std::string> &sources, const std::string &target_folder)
    : m_kind(kind), m_sources(sources), m_target_folder(target_folder), m_is_measured(false), m_skips_copied(false)
{
}

void FileJob::Run()
{
    if ((!m_is_measured && !MeasureAll()) || WaitsForAnswer())
    {
        return;
    }
    for (size_t i = 0; i < m_sources.size(); i++)
    {
        if (IsCancelled() || (!RunOne(i) && !SkipFailed(m_sources[i])))
        {
            return;
        }
    }
}

bool FileJob::MeasureAll()
{
    if (m_kind != REMOVE)
    {
        m_buffer.resize(COPY_BUFFER_SIZE);
        SetTargetFolder(m_target_folder);
    }
    ChooseTargetNames();
    SetStatus(Translated("Counting files..."));
    for (size_t i = 0; i < m_sources.size(); i++)
    {
        if (!Measure(m_sources[i], TargetOf(i)) && !SkipFailed(m_sources[i]))
        {
            return false;
        }
    }
    m_is_measured = HasRoom();
    return m_is_measured;
}

void FileJob::ChooseTargetNames()
{
    if (!m_target_names.empty())
    {
        return;
    }
    std::vector<std::string> names;
    for (size_t i = 0; i < m_sources.size(); i++)
    {
        names.push_back(FileNameOf(m_sources[i]));
    }
    m_target_names = (m_kind == REMOVE) ? names : NamesFor(m_target_folder, names);
    for (size_t i = 0; i < names.size(); i++)
    {
        AddNewName(names[i], m_target_names[i]);
    }
}

std::vector<std::string> FileJob::TargetsOf(const std::vector<FileEntry> &entries, const std::string &folder) const
{
    std::vector<std::string> names;
    for (size_t i = 0; i < entries.size(); i++)
    {
        names.push_back(entries[i].name);
    }
    return (m_kind == REMOVE) ? names : NamesFor(folder, names);
}

std::string FileJob::TargetOf(size_t source) const
{
    return JoinPath(m_target_folder, m_target_names[source]);
}

bool FileJob::RunOne(size_t index)
{
    const std::string &source = m_sources[index];
    if (m_kind == REMOVE)
    {
        return Remove(source);
    }

    const std::string target = TargetOf(index);
    // Into itself: a file would be emptied, a folder would never end
    if (IsSameOrInside(m_target_folder, source) || IsSameOrInside(target, source))
    {
        SetError(Say("%1 can't go into itself.", ShownPath(source)));
        return false;
    }
    if (m_kind == MOVE && is_same_drive(source, target))
    {
        return MoveWithinDrive(source, target);
    }
    // The originals are only deleted once everything arrived
    return Copy(source, target) && (m_kind == COPY || Remove(source));
}

// Everything is looked at before anything is copied, so a name or size the
// target can't hold doesn't show halfway
bool FileJob::Measure(const std::string &path, const std::string &target)
{
    FileEntry entry = {"", true, 0, {0, 0}};
    if (!IsDriveRoot(path) && !FindItem(path, entry))
    {
        return Fail(path, GetLastError());
    }
    return MeasureOne(entry, path, target);
}

bool FileJob::MeasureOne(const FileEntry &entry, const std::string &path, const std::string &target)
{
    if (IsCancelled())
    {
        return false;
    }
    const std::string problem = (m_kind == REMOVE) ? "" : WhyNotStorable(target, entry.is_folder ? 0 : entry.size);
    if (!problem.empty())
    {
        SetError(ShownPath(path) + ": " + problem);
        return false;
    }
    AddWork(entry.is_folder ? 0 : entry.size);
    const bool stays_on_drive = m_kind == MOVE && is_same_drive(path, target);
    if (m_kind != REMOVE && !stays_on_drive && !entry.is_folder && !IsCopied(entry, target))
    {
        NeedRoom(target, entry.size);
    }
    std::vector<FileEntry> entries;
    if (entry.is_folder && !ListFolder(path, entries))
    {
        return Fail(path, GetLastError());
    }
    const std::vector<std::string> targets = TargetsOf(entries, target);
    for (size_t i = 0; i < entries.size(); i++)
    {
        const std::string inside = JoinPath(path, entries[i].name);
        AddNewName(entries[i].name, targets[i]);
        if (!MeasureOne(entries[i], inside, JoinPath(target, targets[i])) && !SkipFailed(inside))
        {
            return false;
        }
    }
    return true;
}

bool FileJob::IsCopied(const FileEntry &original, const std::string &target) const
{
    FileEntry there;
    return m_skips_copied && FindItem(target, there) && !there.is_folder && there.size == original.size;
}

bool FileJob::Copy(const std::string &source, const std::string &target)
{
    if (IsCancelled())
    {
        return false;
    }
    if (Skipped().Has(source))
    {
        return true;
    }
    if (FolderExists(source))
    {
        return CopyFolder(source, target);
    }
    const bool is_copied = CopyOneFile(source, target);
    if (is_copied && m_kind == MOVE)
    {
        m_moved.insert(source);
    }
    return is_copied;
}

bool FileJob::CopyFolder(const std::string &source, const std::string &target)
{
    if (!FolderExists(target) && !MakeFolder(target))
    {
        return Fail(target, GetLastError());
    }
    std::vector<FileEntry> entries;
    if (!ListFolder(source, entries))
    {
        return Fail(source, GetLastError());
    }
    AddDone(1);
    const std::vector<std::string> targets = TargetsOf(entries, target);
    for (size_t i = 0; i < entries.size(); i++)
    {
        const std::string inside = JoinPath(source, entries[i].name);
        if (!Copy(inside, JoinPath(target, targets[i])) && !SkipFailed(inside))
        {
            return false;
        }
    }
    return true;
}

// Cancelled or failed: the unfinished file goes
bool FileJob::CopyOneFile(const std::string &source, const std::string &target)
{
    SetStatus(FileNameOf(source));
    FileEntry original;
    FileStream source_file;
    if (!FindItem(source, original) || !source_file.Open(source, FileStream::READ))
    {
        return Fail(source, GetLastError());
    }
    if (IsCopied(original, target))
    {
        AddSkipped(1 + original.size);
        return true;
    }
    FileStream target_file;
    if (!target_file.Open(target, FileStream::WRITE_NEW))
    {
        return Fail(target, GetLastError());
    }

    bool copied = CopyContents(source_file, target_file);
    DWORD error = GetLastError();
    if (copied)
    {
        target_file.SetModifiedTime(original.modified);
        copied = target_file.Close();
        error = GetLastError();
    }
    if (!copied)
    {
        target_file.Close();
        RemoveFile(target);
        return IsCancelled() ? false : Fail(target, error);
    }
    AddDone(1);
    return true;
}

bool FileJob::CopyContents(FileStream &source, FileStream &target)
{
    while (!IsCancelled())
    {
        DWORD read = 0;
        if (!source.Read(&m_buffer[0], (DWORD)m_buffer.size(), read))
        {
            return false;
        }
        if (read == 0)
        {
            return true;
        }
        if (!target.Write(&m_buffer[0], read))
        {
            return false;
        }
        AddDone(read);
    }
    return false;
}

bool FileJob::MoveWithinDrive(const std::string &source, const std::string &target)
{
    SetStatus(FileNameOf(source));
    if (Skipped().Has(source))
    {
        return true;
    }
    if (Skipped().HasInside(source))
    {
        return (FolderExists(target) || MakeFolder(target)) ? MergeFolder(source, target) : Fail(target, GetLastError());
    }
    if (RenameItem(source, target))
    {
        return true;
    }
    const DWORD error = GetLastError();
    const bool is_folder = FolderExists(source);
    if (is_folder && FolderExists(target))
    {
        return MergeFolder(source, target);
    }
    if (!is_folder && FileExists(target))
    {
        return (RemoveFile(target) && RenameItem(source, target)) || Fail(target, GetLastError());
    }
    return Fail(source, error);
}

bool FileJob::MergeFolder(const std::string &source, const std::string &target)
{
    std::vector<FileEntry> entries;
    if (!ListFolder(source, entries))
    {
        return Fail(source, GetLastError());
    }
    for (size_t i = 0; i < entries.size(); i++)
    {
        const std::string inside = JoinPath(source, entries[i].name);
        if (IsCancelled() || (!MoveWithinDrive(inside, JoinPath(target, entries[i].name)) && !SkipFailed(inside)))
        {
            return false;
        }
        AddSkipped(1 + (entries[i].is_folder ? 0 : entries[i].size));
    }
    return RemoveEmptied(source);
}

bool FileJob::RemoveEmptied(const std::string &folder)
{
    return Skipped().HasInside(folder) || RemoveEmptyFolder(folder) || Fail(folder, GetLastError());
}

bool FileJob::Remove(const std::string &path)
{
    if (IsCancelled())
    {
        return false;
    }
    if (Skipped().Has(path))
    {
        return true;
    }
    if (!FolderExists(path))
    {
        SetStatus(FileNameOf(path));
        const bool stays = m_kind == MOVE && m_moved.count(path) == 0;
        return stays || RemoveFile(path) || Fail(path, GetLastError());
    }
    std::vector<FileEntry> entries;
    if (!ListFolder(path, entries))
    {
        return Fail(path, GetLastError());
    }
    for (size_t i = 0; i < entries.size(); i++)
    {
        const std::string inside = JoinPath(path, entries[i].name);
        if (!Remove(inside) && !SkipFailed(inside))
        {
            return false;
        }
    }
    return RemoveEmptied(path);
}
