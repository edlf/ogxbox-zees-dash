#include "entry_pane.h"
#include "text_utils.h"
#include <algorithm>

std::string EntryPane::RowName(size_t entry) const
{
    const FileEntry &file = m_entries[entry];
    return file.is_folder ? file.name + "\\" : file.name;
}

void EntryPane::Select(const std::string &name)
{
    int selected = 0;
    for (size_t i = 0; i < m_entries.size(); i++)
    {
        if (EqualsIgnoreCase(m_entries[i].name, name))
        {
            selected = (int)i;
        }
    }
    m_list.Reset((int)m_entries.size(), selected);
}

size_t EntryPane::MarkedCount() const
{
    return std::count(m_marked.begin(), m_marked.end(), true);
}

void EntryPane::MarkSelected()
{
    if (!ShowsDrives() && !m_entries.empty())
    {
        const int selected = m_list.Selected();
        m_marked[selected] = !m_marked[selected];
        m_list.MoveBy(1);
    }
}

void EntryPane::InvertMarks()
{
    for (size_t i = 0; i < m_marked.size() && !ShowsDrives(); i++)
    {
        m_marked[i] = !m_marked[i];
    }
}

void EntryPane::Mark(const std::vector<std::string> &names)
{
    for (size_t i = 0; i < m_entries.size(); i++)
    {
        m_marked[i] = std::find(names.begin(), names.end(), m_entries[i].name) != names.end();
    }
}

std::vector<FileEntry> EntryPane::Chosen() const
{
    std::vector<FileEntry> chosen;
    if (ShowsDrives() || m_entries.empty())
    {
        return chosen;
    }
    for (size_t i = 0; i < m_entries.size(); i++)
    {
        if (m_marked[i])
        {
            chosen.push_back(m_entries[i]);
        }
    }
    if (chosen.empty())
    {
        chosen.push_back(Selected());
    }
    return chosen;
}

std::vector<std::string> EntryPane::ChosenNames() const
{
    const std::vector<FileEntry> chosen = Chosen();
    std::vector<std::string> names;
    for (size_t i = 0; i < chosen.size(); i++)
    {
        names.push_back(chosen[i].name);
    }
    return names;
}

std::vector<std::string> EntryPane::MarkedNames() const
{
    return (MarkedCount() > 0) ? ChosenNames() : std::vector<std::string>();
}
