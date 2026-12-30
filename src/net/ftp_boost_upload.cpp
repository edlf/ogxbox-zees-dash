#include "ftp_boost_upload.h"
#include "path_utils.h"
#include "translation.h"
#include <map>
#include <string.h>

static const size_t BUFFER_SIZE = 256 * 1024;

FtpBoostUpload::FtpBoostUpload(FtpClient &client, FtpWatcher &watcher)
    : m_client(client), m_watcher(watcher), m_buffer(BUFFER_SIZE), m_sent_count(0), m_is_started(false)
{
}

bool FtpBoostUpload::Run(const std::vector<QueuedTransfer> &steps)
{
    Arrange(steps);
    Connection data;
    if (!m_client.OpenBoost(m_entries, data))
    {
        return false;
    }
    m_is_started = true;
    const bool is_sent = SendFiles(data);
    return m_client.CloseBoost(data, is_sent) && m_damaged.empty();
}

void FtpBoostUpload::Arrange(const std::vector<QueuedTransfer> &steps)
{
    std::map<std::string, std::vector<size_t>> files_in;
    for (size_t i = 0; i < steps.size(); i++)
    {
        if (!steps[i].is_folder)
        {
            files_in[ParentFtpPath(steps[i].target)].push_back(i);
        }
    }
    for (size_t i = 0; i < steps.size(); i++)
    {
        if (steps[i].is_folder)
        {
            AddEntry(steps[i]);
            const std::vector<size_t> &files = files_in[steps[i].target];
            for (size_t j = 0; j < files.size(); j++)
            {
                AddEntry(steps[files[j]]);
                m_files.push_back(steps[files[j]]);
            }
        }
    }
}

void FtpBoostUpload::AddEntry(const QueuedTransfer &step)
{
    BoostEntry entry;
    entry.is_folder = step.is_folder;
    entry.name = step.is_folder ? step.target : FtpFileName(step.target);
    entry.size = step.size;
    m_entries.push_back(entry);
}

bool FtpBoostUpload::SendFiles(Connection &data)
{
    for (size_t i = 0; i < m_files.size(); i++)
    {
        if (m_watcher.IsStopped())
        {
            return false;
        }
        if (!SendFile(m_files[i], data))
        {
            m_problem = data.Problem();
            return false;
        }
    }
    return true;
}

bool FtpBoostUpload::SendFile(const QueuedTransfer &step, Connection &data)
{
    FileStream file;
    bool is_readable = file.Open(step.source, FileStream::READ);
    bool is_connected = true;
    unsigned long long left = step.size;
    while (left > 0 && is_connected && !m_watcher.IsStopped())
    {
        const DWORD wanted = (left < m_buffer.size()) ? (DWORD)left : (DWORD)m_buffer.size();
        DWORD size = 0;
        is_readable = is_readable && file.Read(&m_buffer[0], wanted, size) && size == wanted;
        if (!is_readable)
        {
            memset(&m_buffer[0], 0, wanted);
        }
        is_connected = data.Send(&m_buffer[0], (int)wanted, m_watcher);
        if (is_connected)
        {
            m_watcher.OnMoved(wanted);
            left -= wanted;
        }
    }
    if (!is_readable)
    {
        m_problem = Say("%1 can't be read.", FtpFileName(step.target));
    }
    if (is_readable && left == 0)
    {
        m_sent_count++;
    }
    else if (left == 0 || left < step.size)
    {
        m_damaged.push_back(step.target);
    }
    return is_connected && !m_watcher.IsStopped();
}
