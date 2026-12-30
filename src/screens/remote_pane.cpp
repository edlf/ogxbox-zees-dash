#include "remote_pane.h"

void RemotePane::Show(const RemoteFolder &folder, const std::string &selected)
{
    m_folder = folder.path;
    m_entries = folder.entries;
    ClearMarks();
    Select(selected);
}

std::string RemotePane::RowName(size_t entry) const
{
    return m_entries[entry].name + (m_entries[entry].is_folder ? "/" : "");
}

std::string RemotePane::SelectedPath() const
{
    return JoinFtpPath(m_folder, Selected().name);
}

RemoteFolder RemotePane::ChosenEntries() const
{
    const RemoteFolder chosen = {m_folder, Chosen()};
    return chosen;
}
