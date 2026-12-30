#ifndef REMOTE_PANE_H_
#define REMOTE_PANE_H_

#include "entry_pane.h"
#include "ftp_tasks.h"

// The pane with a folder of an FTP server, as it was read last
class RemotePane : public EntryPane
{
  public:
    // Selects the entry with that name, if there is one
    void Show(const RemoteFolder &folder, const std::string &selected);
    const std::string &Folder() const
    {
        return m_folder;
    }
    std::string Place() const
    {
        return m_folder;
    }
    std::string RowName(size_t entry) const;
    std::string SelectedPath() const;
    // With their folder
    RemoteFolder ChosenEntries() const;

  private:
    std::string m_folder;
};

#endif // REMOTE_PANE_H_
