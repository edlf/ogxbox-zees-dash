#include "archive_jobs.h"
#include "fatx_names.h"
#include "file_sink.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"
#include <set>

static const size_t PACK_CHUNK = 64 * 1024;

void ArchiveListJob::Run()
{
    ArchiveFile archive;
    SetStatus(Translated("Reading the archive..."));
    if (archive.Open(m_path))
    {
        m_entries = archive.Entries();
    }
    else
    {
        SetError(FileNameOf(m_path) + ": " + archive.Error());
    }
}

UnpackJob::UnpackJob(const ArchiveSelection &selection, const std::string &target_folder)
    : m_selection(selection), m_target_folder(target_folder), m_is_measured(false), m_file(NULL)
{
}

bool UnpackJob::IsChosen(const ArchiveEntry &entry) const
{
    // Windows' tar has the folder itself in its zips, as "./"
    if (entry.path.empty())
    {
        return false;
    }
    for (size_t i = 0; i < m_selection.names.size(); i++)
    {
        if (IsSameOrInside(entry.path, JoinPath(m_selection.folder, m_selection.names[i])))
        {
            return true;
        }
    }
    return m_selection.names.empty();
}

std::string UnpackJob::PathBelow(const ArchiveEntry &entry) const
{
    const size_t above = m_selection.folder.empty() ? 0 : m_selection.folder.size() + 1;
    return entry.path.substr(above);
}

// Each folder counts once, whatever is in it
void UnpackJob::CountNewNames(const std::vector<std::string> &paths, const std::vector<std::string> &targets)
{
    std::set<std::string> counted;
    for (size_t i = 0; i < paths.size(); i++)
    {
        std::string path = paths[i];
        std::string target = targets[i];
        while (path != target && counted.insert(path).second)
        {
            AddNewName(FileNameOf(path), FileNameOf(target));
            path = path.substr(0, path.find('\\') == std::string::npos ? 0 : path.rfind('\\'));
            target = target.substr(0, target.find('\\') == std::string::npos ? 0 : target.rfind('\\'));
        }
    }
}

void UnpackJob::ChooseTargets()
{
    std::vector<std::string> paths;
    for (size_t i = 0; i < m_chosen.size(); i++)
    {
        paths.push_back(PathBelow(m_archive.Entries()[m_chosen[i]]));
    }
    const std::vector<std::string> targets = ChangesNamesIn(m_target_folder) ? MakeFatxPaths(paths) : paths;
    CountNewNames(paths, targets);
    for (size_t i = 0; i < paths.size(); i++)
    {
        m_targets.push_back(JoinPath(m_target_folder, targets[i]));
    }
}

bool UnpackJob::Choose()
{
    SetStatus(Translated("Reading the archive..."));
    if (!m_archive.Open(m_selection.archive))
    {
        SetError(FileNameOf(m_selection.archive) + ": " + m_archive.Error());
        return false;
    }
    for (size_t i = 0; i < m_archive.Entries().size(); i++)
    {
        if (IsChosen(m_archive.Entries()[i]))
        {
            m_chosen.push_back(i);
        }
    }
    ChooseTargets();
    return true;
}

// Before anything is written, so a name or size the target can't hold doesn't
// show halfway
bool UnpackJob::Measure()
{
    SetTargetFolder(m_target_folder);
    for (size_t i = 0; i < m_chosen.size(); i++)
    {
        if (!MeasureOne(i) && !SkipFailed(PathInArchive(i)))
        {
            return false;
        }
    }
    m_is_measured = HasRoom();
    return m_is_measured;
}

bool UnpackJob::MeasureOne(size_t chosen)
{
    const ArchiveEntry &entry = m_archive.Entries()[m_chosen[chosen]];
    const unsigned long long size = entry.is_folder ? 0 : entry.size;
    const std::string problem = WhyNotStorable(m_targets[chosen], size);
    if (!problem.empty())
    {
        SetError(entry.path + ": " + problem);
        return false;
    }
    AddWork(size);
    if (!entry.is_folder)
    {
        NeedRoom(m_targets[chosen], size);
    }
    return true;
}

const std::string &UnpackJob::PathInArchive(size_t chosen) const
{
    return m_archive.Entries()[m_chosen[chosen]].path;
}

void UnpackJob::Run()
{
    if (!m_is_measured && (!Choose() || !Measure()))
    {
        return;
    }
    if (WaitsForAnswer() || !MakeFolders(m_target_folder))
    {
        return;
    }
    for (size_t i = 0; i < m_chosen.size(); i++)
    {
        const std::string &path = PathInArchive(i);
        if (IsCancelled() || (!Skipped().Has(path) && !UnpackOne(i) && !SkipFailed(path)))
        {
            return;
        }
        AddDone(1);
    }
}

bool UnpackJob::MakeFolders(const std::string &folder)
{
    if (folder == m_made_folder || IsDriveRoot(folder) || FolderExists(folder))
    {
        return true;
    }
    if (!MakeFolders(ParentPath(folder)))
    {
        return false;
    }
    if (!MakeFolder(folder))
    {
        return Fail(folder, GetLastError());
    }
    m_made_folder = folder;
    return true;
}

// Cancelled or failed: the unfinished file goes
bool UnpackJob::UnpackOne(size_t chosen)
{
    const size_t index = m_chosen[chosen];
    const ArchiveEntry &entry = m_archive.Entries()[index];
    const std::string &target = m_targets[chosen];
    SetStatus(FileNameOf(entry.path));
    if (entry.is_folder)
    {
        return MakeFolders(target);
    }
    FileStream file;
    if (!MakeFolders(ParentPath(target)))
    {
        return false;
    }
    if (!file.Open(target, FileStream::WRITE_NEW))
    {
        return Fail(target, GetLastError());
    }
    m_file = &file;
    bool unpacked = m_archive.Extract(index, *this);
    DWORD error = GetLastError();
    m_file = NULL;
    if (!unpacked && !m_archive.Error().empty())
    {
        SetError(entry.path + ": " + m_archive.Error());
    }
    else if (unpacked)
    {
        if (entry.modified.seconds != 0)
        {
            file.SetModifiedTime(ToFileTime(entry.modified.seconds, entry.modified.is_local));
        }
        unpacked = file.Close();
        error = GetLastError();
    }
    if (!unpacked)
    {
        file.Close();
        RemoveFile(target);
        return IsCancelled() || !Error().empty() ? false : Fail(target, error);
    }
    return true;
}

bool UnpackJob::Write(const void *data, size_t size)
{
    if (IsCancelled() || !m_file->Write(data, (DWORD)size))
    {
        return false;
    }
    AddDone(size);
    return true;
}

bool UnpackJob::Pass(size_t)
{
    return !IsCancelled();
}

ZipJob::ZipJob(const std::vector<std::string> &sources, const std::string &zip) : m_sources(sources), m_zip(zip), m_is_empty(true)
{
}

void ZipJob::Run()
{
    SetStatus(Translated("Counting files..."));
    for (size_t i = 0; i < m_sources.size(); i++)
    {
        if (!Collect(m_sources[i], FileNameOf(m_sources[i])) && !SkipFailed(m_sources[i]))
        {
            return;
        }
    }
    if (m_items.empty())
    {
        return;
    }
    if (!m_file.Open(m_zip, FileStream::WRITE_NEW))
    {
        Fail(m_zip, GetLastError());
        return;
    }
    const bool packed = PackAll();
    const DWORD error = GetLastError();
    if (packed && !m_is_empty)
    {
        return;
    }
    m_file.Close();
    RemoveFile(m_zip);
    if (!packed && !IsCancelled() && Error().empty())
    {
        Fail(m_zip, error);
    }
}

bool ZipJob::Collect(const std::string &path, const std::string &name)
{
    Item item;
    item.source = path;
    item.name = name;
    return FindItem(path, item.entry) ? CollectOne(item) : Fail(path, GetLastError());
}

bool ZipJob::CollectOne(const Item &item)
{
    if (IsCancelled())
    {
        return false;
    }
    if (EqualsIgnoreCase(item.source, m_zip))
    {
        return true; // It isn't packed into itself
    }
    std::vector<FileEntry> entries;
    if (item.entry.is_folder && !ListFolder(item.source, entries))
    {
        return Fail(item.source, GetLastError());
    }
    m_items.push_back(item);
    AddWork(item.entry.is_folder ? 0 : item.entry.size);
    for (size_t i = 0; i < entries.size(); i++)
    {
        const Item inside = {JoinPath(item.source, entries[i].name), JoinPath(item.name, entries[i].name), entries[i]};
        if (!CollectOne(inside) && !SkipFailed(inside.source))
        {
            return false;
        }
    }
    return true;
}

// False with an error of its own, or GetLastError()'s for the zip
bool ZipJob::PackAll()
{
    ZipWriter writer(*this);
    const bool packed = PackItems(writer) && writer.Finish();
    m_is_empty = writer.IsEmpty();
    if (writer.IsTooLarge())
    {
        SetError(Translated("It's more than a zip can hold: 4 GB or 65535 files."));
    }
    return packed && m_file.Close();
}

bool ZipJob::PackItems(ZipWriter &writer)
{
    for (size_t i = 0; i < m_items.size(); i++)
    {
        const bool packed = PackOne(writer, m_items[i]);
        const bool is_zip_broken = !packed && Error().empty();
        if (is_zip_broken || (!packed && !SkipFailed(m_items[i].source)))
        {
            return false;
        }
        AddDone(1);
    }
    return true;
}

static unsigned int dos_time_of(const FILETIME &time)
{
    FILETIME local;
    SYSTEMTIME parts;
    if (!FileTimeToLocalFileTime(&time, &local) || !FileTimeToSystemTime(&local, &parts))
    {
        memset(&parts, 0, sizeof(parts));
    }
    return ToDosTime(parts.wYear, parts.wMonth, parts.wDay, parts.wHour, parts.wMinute, parts.wSecond);
}

bool ZipJob::PackOne(ZipWriter &writer, const Item &item)
{
    const unsigned int time = dos_time_of(item.entry.modified);
    SetStatus(FileNameOf(item.source));
    if (item.entry.is_folder)
    {
        return writer.AddFolder(item.name, time);
    }
    FileStream source;
    if (!source.Open(item.source, FileStream::READ))
    {
        return Fail(item.source, GetLastError());
    }
    return writer.BeginFile(item.name, time) && PackContents(writer, source, item.source) && writer.EndFile();
}

// What can't be read to its end isn't left in the zip
bool ZipJob::PackContents(ZipWriter &writer, FileStream &source, const std::string &path)
{
    std::vector<unsigned char> chunk(PACK_CHUNK);
    DWORD read = 0;
    do
    {
        if (!source.Read(&chunk[0], (DWORD)chunk.size(), read))
        {
            const DWORD error = GetLastError();
            return writer.DropFile() && Fail(path, error);
        }
        if (IsCancelled() || !writer.WriteFile(&chunk[0], read))
        {
            return false;
        }
        AddDone(read);
    } while (read > 0);
    return true;
}

bool ZipJob::Write(const void *data, size_t size)
{
    return !IsCancelled() && m_file.Write(data, (DWORD)size);
}

bool ZipJob::GoBackTo(unsigned long long offset)
{
    return FileSink(m_file).GoBackTo(offset);
}
