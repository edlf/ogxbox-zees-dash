#include "ftp_tasks.h"

void FtpTask::Run()
{
    m_client.SetWatcher(*this);
    if (!RunOnClient())
    {
        SetError(m_client.Problem());
    }
}

void FtpTask::OnMoved(DWORD bytes)
{
    AddDone(bytes);
}

bool FtpConnect::RunOnClient()
{
    SetStatus(m_server.host);
    if (!m_client.Connect(m_server))
    {
        return false;
    }
    m_folder.path = m_server.remote_folder;
    if (!m_folder.path.empty() && m_client.ListFolder(m_folder.path, m_folder.entries))
    {
        return true;
    }
    return m_client.ReadFirstFolder(m_folder.path) && m_client.ListFolder(m_folder.path, m_folder.entries);
}

bool FtpReadFolder::RunOnClient()
{
    SetStatus(m_folder.path);
    return m_client.ListFolder(m_folder.path, m_folder.entries);
}

bool FtpCommands::RunOnClient()
{
    bool is_done = true;
    for (size_t i = 0; i < m_commands.size() && is_done; i++)
    {
        SetStatus(m_commands[i]);
        is_done = m_client.Execute(m_commands[i]);
    }
    return is_done;
}

bool FtpDelete::RunOnClient()
{
    return DeleteAll(m_chosen);
}

bool FtpDelete::DeleteAll(const RemoteFolder &folder)
{
    bool is_done = true;
    for (size_t i = 0; i < folder.entries.size() && is_done; i++)
    {
        const FileEntry &entry = folder.entries[i];
        RemoteFolder inside;
        inside.path = JoinFtpPath(folder.path, entry.name);
        SetStatus(entry.name);
        // Never what a link leads to
        is_done = entry.is_folder && !entry.is_link
                      ? m_client.ListFolder(inside.path, inside.entries) && DeleteAll(inside) && m_client.Execute("RMD " + inside.path)
                      : m_client.Execute("DELE " + inside.path);
    }
    return is_done;
}

bool FtpCleanUp::RunOnClient()
{
    for (size_t i = 0; i < m_paths.size() && !IsCancelled(); i++)
    {
        SetStatus(FtpFileName(m_paths[i]));
        m_client.Execute("DELE " + m_paths[i]);
    }
    return true;
}
