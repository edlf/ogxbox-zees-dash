#include "file_pane.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"

FilePane::FilePane(const Drives &drives) : m_drives(drives), m_drives_version(0), m_shows_all(true)
{
    m_order.key = SORT_BY_NAME;
    m_order.is_reversed = false;
}

void FilePane::ShowOnly(const std::string &extensions)
{
    m_shows_all = false;
    m_extensions = extensions;
}

void FilePane::DropOtherFiles()
{
    std::vector<FileEntry> kept;
    for (size_t i = 0; i < m_entries.size(); i++)
    {
        const std::string extension = " " + ExtensionOf(m_entries[i].name) + " ";
        if (m_entries[i].is_folder || m_extensions.find(extension) != std::string::npos)
        {
            kept.push_back(m_entries[i]);
        }
    }
    m_entries.swap(kept);
}

std::string FilePane::OpenFolder(const std::string &folder)
{
    const std::string problem = Show(folder);
    // On the drive that couldn't be read, so it's easy to try again
    Select(problem.empty() ? "" : folder.substr(0, 2));
    return problem;
}

std::string FilePane::Show(const std::string &folder)
{
    std::string problem;
    m_drives_version = m_drives.External().Version();
    m_folder = folder;
    m_archive.erase();
    m_archived.clear();
    m_entries.clear();
    if (!folder.empty() && !ListFolder(folder, m_entries))
    {
        problem = DescribeFolderError(folder, GetLastError());
        m_folder.erase();
        m_entries.clear();
    }
    if (m_folder.empty())
    {
        ListDrives();
    }
    else if (!m_shows_all)
    {
        DropOtherFiles();
    }
    SortEntries();
    return problem;
}

void FilePane::OpenArchive(const std::string &path, const std::vector<ArchiveEntry> &entries)
{
    m_archive = path;
    m_archived = entries;
    ShowArchiveFolder("");
    Select("");
}

void FilePane::ShowArchiveFolder(const std::string &inside)
{
    const std::vector<ArchiveEntry> found = ListArchiveFolder(m_archived, inside);
    const FILETIME unknown = {0, 0};
    m_inside = inside;
    m_entries.clear();
    for (size_t i = 0; i < found.size(); i++)
    {
        const ArchiveTime &modified = found[i].modified;
        const FileEntry entry = {
            found[i].path, found[i].is_folder, found[i].size, modified.seconds == 0 ? unknown : ToFileTime(modified.seconds, modified.is_local)};
        m_entries.push_back(entry);
    }
    SortEntries();
}

void FilePane::ListDrives()
{
    const std::string letters = m_drives.MountedLetters() + m_drives.UnformattedLetters();
    for (size_t i = 0; i < letters.size(); i++)
    {
        // The disc isn't asked for its space, so it can stay still
        const bool is_asked = letters[i] != 'D' && m_drives.IsMounted(letters[i]);
        const FileEntry entry = {std::string(1, letters[i]) + ":", true, is_asked ? m_drives.Space(letters[i]).free : 0, {0, 0}};
        m_entries.push_back(entry);
    }
}

// Drives stay in their own order
void FilePane::SortEntries()
{
    if (!ShowsDrives())
    {
        SortFiles(m_entries, m_order);
    }
    ClearMarks();
}

std::string FilePane::OpenSelected()
{
    if (IsInArchive())
    {
        ShowArchiveFolder(JoinPath(m_inside, Selected().name));
        Select("");
        return "";
    }
    return OpenFolder(SelectedPath());
}

std::string FilePane::GoUp()
{
    if (IsInArchive() && !m_inside.empty())
    {
        const std::string from = FileNameOf(m_inside);
        ShowArchiveFolder(ParentPath(m_inside));
        Select(from);
        return "";
    }
    const std::string from = IsInArchive() ? FileNameOf(m_archive) : IsDriveRoot(m_folder) ? m_folder.substr(0, 2) : FileNameOf(m_folder);
    const std::string problem = Show(IsInArchive() ? m_folder : ParentPath(m_folder));
    Select(from);
    return problem;
}

int FilePane::RowOf(const std::string &name, int fallback) const
{
    int row = fallback;
    for (size_t i = 0; i < m_entries.size(); i++)
    {
        row = (m_entries[i].name == name) ? (int)i : row;
    }
    return row;
}

void FilePane::FollowDrives()
{
    if (m_drives_version == m_drives.External().Version())
    {
        return;
    }
    m_drives_version = m_drives.External().Version();
    if (ShowsDrives())
    {
        Refresh();
    }
    else if (!m_drives.IsMounted(m_folder[0]))
    {
        OpenFolder("");
    }
}

std::string FilePane::Refresh()
{
    const int selected = m_list.Selected();
    const std::string drive = (ShowsDrives() && !m_entries.empty()) ? Selected().name : "";
    std::string problem;
    if (IsInArchive() && FileExists(m_archive))
    {
        ShowArchiveFolder(m_inside);
    }
    else
    {
        problem = Show(m_folder);
    }
    m_list.Reset((int)m_entries.size(), RowOf(drive, selected));
    return problem;
}

std::string FilePane::Place() const
{
    if (ShowsDrives())
    {
        return Translated("Drives");
    }
    return ShownPath(!IsInArchive() ? m_folder : m_inside.empty() ? m_archive : JoinPath(m_archive, m_inside));
}

std::string FilePane::RowName(size_t entry) const
{
    if (ShowsDrives())
    {
        const char letter = m_entries[entry].name[0];
        return DriveName(letter) + ":  " + m_drives.Describe(letter);
    }
    return EntryPane::RowName(entry);
}

std::string FilePane::SelectedPath() const
{
    return NormalizePath(JoinPath(m_folder, Selected().name));
}

// The same again turns it around. The marks and the selection stay.
void FilePane::SortBy(FileSortKey key)
{
    const std::string selected = m_entries.empty() ? "" : Selected().name;
    const std::vector<std::string> marked = MarkedNames();
    m_order.is_reversed = (key == m_order.key) && !m_order.is_reversed;
    m_order.key = key;
    SortEntries();
    Mark(marked);
    Select(selected);
}

std::vector<std::string> FilePane::ChosenPaths() const
{
    std::vector<std::string> paths = ChosenNames();
    for (size_t i = 0; i < paths.size(); i++)
    {
        paths[i] = JoinPath(m_folder, paths[i]);
    }
    return paths;
}

ArchiveSelection FilePane::ChosenInArchive() const
{
    const ArchiveSelection selection = {m_archive, m_inside, ChosenNames()};
    return selection;
}
