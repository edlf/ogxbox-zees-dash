#ifndef FILE_PANE_H_
#define FILE_PANE_H_

#include "archive.h"
#include "archive_jobs.h"
#include "drives.h"
#include "entry_pane.h"
#include "file_order.h"
#include <string>
#include <vector>

// What a pane of the file manager shows: a folder, the inside of an archive, or
// the drives. Nothing here is drawn. Those that return a string say why the
// place can't be read, and the pane goes to the drives then.
class FilePane : public EntryPane
{
  public:
    explicit FilePane(const Drives &drives);

    // Of the files in folders, those that end in one of extensions: " png jpg ",
    // with a space around each. For what is opened after.
    void ShowOnly(const std::string &extensions);
    // Empty for the drives
    std::string OpenFolder(const std::string &folder);
    // A file in the folder that is shown
    void OpenArchive(const std::string &path, const std::vector<ArchiveEntry> &entries);
    // The selected folder or drive
    std::string OpenSelected();
    // Selects where it came from
    std::string GoUp();
    // The same place again, at about the same row
    std::string Refresh();
    // After a drive came or went: the drives there are now, also if the folder's own one went
    void FollowDrives();
    bool ShowsDrives() const
    {
        return m_folder.empty();
    }
    bool IsInArchive() const
    {
        return !m_archive.empty();
    }
    // On a disc and in archives nothing changes
    bool IsWritable() const
    {
        return !ShowsDrives() && !IsInArchive() && m_folder[0] != 'D';
    }
    // On the drive. In an archive the one the archive is in.
    const std::string &Folder() const
    {
        return m_folder;
    }
    std::string Place() const;
    // "usb0:  KINGSTON" too
    std::string RowName(size_t entry) const;
    // Not in archives
    std::string SelectedPath() const;

    void SortBy(FileSortKey key);
    const FileOrder &Order() const
    {
        return m_order;
    }

    // As EntryPane::Chosen()
    std::vector<std::string> ChosenPaths() const;
    ArchiveSelection ChosenInArchive() const;

  private:
    std::string Show(const std::string &folder);
    void ShowArchiveFolder(const std::string &inside);
    void ListDrives();
    int RowOf(const std::string &name, int fallback) const;
    void DropOtherFiles();
    void SortEntries();

    const Drives &m_drives;
    int m_drives_version;  // Of what is shown
    std::string m_folder;  // Empty: the drives
    std::string m_archive; // Its file, empty if none is open
    std::string m_inside;  // Folder in the archive
    std::vector<ArchiveEntry> m_archived;
    FileOrder m_order;
    bool m_shows_all;
    std::string m_extensions; // Otherwise only these
};

#endif // FILE_PANE_H_
