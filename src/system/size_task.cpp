#include "size_task.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"

void SizeTask::Run()
{
    for (size_t i = 0; i < m_paths.size(); i++)
    {
        FileEntry entry;
        const unsigned long long cluster_bytes = ReadDriveRoom(m_paths[i]).cluster_bytes;
        m_cluster_bytes = (cluster_bytes > 0) ? cluster_bytes : 1;
        if (FindItem(m_paths[i], entry))
        {
            Add(entry, m_paths[i]);
        }
        else
        {
            m_all_read = false;
        }
    }
}

void SizeTask::Add(const FileEntry &entry, const std::string &path)
{
    if (!entry.is_folder)
    {
        m_files++;
        m_bytes += entry.size;
        m_disk_bytes += (entry.size + m_cluster_bytes - 1) / m_cluster_bytes * m_cluster_bytes;
        return;
    }
    m_folders++;
    SetStatus(Say("%1 so far", FormatSize(m_bytes)));
    std::vector<FileEntry> entries;
    m_all_read = ListFolder(path, entries) && m_all_read;
    for (size_t i = 0; i < entries.size() && !IsStopping(); i++)
    {
        Add(entries[i], JoinPath(path, entries[i].name));
    }
}
