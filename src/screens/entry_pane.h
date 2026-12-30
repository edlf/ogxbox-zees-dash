#ifndef ENTRY_PANE_H_
#define ENTRY_PANE_H_

#include "files.h"
#include "list_view.h"
#include <string>
#include <vector>

// The entries a pane of files shows, with its selection and marks. Nothing here
// is drawn.
class EntryPane
{
  public:
    virtual ~EntryPane()
    {
    }
    // For its title
    virtual std::string Place() const = 0;
    // "Games\\", "notes.txt"
    virtual std::string RowName(size_t entry) const;
    // Drives instead of files, which can't be marked
    virtual bool ShowsDrives() const
    {
        return false;
    }

    // The first entry if there is none with that name
    void Select(const std::string &name);

    const std::vector<FileEntry> &Entries() const
    {
        return m_entries;
    }
    ListView &List()
    {
        return m_list;
    }
    const ListView &List() const
    {
        return m_list;
    }
    // Only if there are entries
    const FileEntry &Selected() const
    {
        return m_entries[m_list.Selected()];
    }

    bool IsMarked(size_t entry) const
    {
        return m_marked[entry];
    }
    size_t MarkedCount() const;
    void MarkSelected();
    void InvertMarks();
    // The marked entries, or the selected one. None in the list of drives.
    std::vector<FileEntry> Chosen() const;
    std::vector<std::string> ChosenNames() const;
    // Without the selected one
    std::vector<std::string> MarkedNames() const;
    // Those that are there, and no others
    void Mark(const std::vector<std::string> &names);

  protected:
    void ClearMarks()
    {
        m_marked.assign(m_entries.size(), false);
    }

    std::vector<FileEntry> m_entries;
    ListView m_list;

  private:
    std::vector<bool> m_marked;
};

#endif // ENTRY_PANE_H_
