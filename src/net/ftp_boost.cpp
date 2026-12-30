#include "ftp_boost.h"
#include "files.h"
#include "ftp_session.h"
#include "path_utils.h"
#include "sockets.h"
#include "text_utils.h"

static const DWORD POLL_MS = 250;
static const DWORD STALL_LIMIT_MS = 60 * 1000;
static const size_t BUFFER_SIZE = 256 * 1024;
static const int LINES_MAX = 50000;

FtpBoost::FtpBoost(FtpSession &session, FtpServer &server) : m_session(session), m_server(server), m_port(server), m_folder(session.Folder()), m_failed_count(0)
{
}

void FtpBoost::Upload(int line_count)
{
    if (line_count <= 0 || line_count > LINES_MAX)
    {
        m_session.Reply("501 It needs the number of folders and files.");
        return;
    }
    m_session.Reply("226 Initiating Boost Mode. Start sending list.");
    if (!ReadList(line_count))
    {
        m_session.Reply("501 That isn't a list of folders and files.");
        return;
    }
    const int port = m_port.Listen();
    if (port == 0)
    {
        m_session.Reply("425 No port is free.");
        return;
    }
    m_session.Reply(FormatText("226 - %d %d", (int)m_entries.size(), port));
    const SOCKET data = m_port.Open();
    m_server.BeginTransfer(FTP_RECEIVING);
    const bool complete = data != INVALID_SOCKET && ReceiveEntries(data);
    m_server.EndTransfer(FTP_RECEIVING);
    if (data != INVALID_SOCKET)
    {
        closesocket(data);
    }
    m_session.Reply(!complete             ? "426 Socket error during transfer. Boost Mode terminated."
                    : m_failed_count != 0 ? FormatText("452 Ending Boost Mode. %d files or folders couldn't be written.", m_failed_count)
                                          : "226 Ending Boost Mode. Transfer Complete.");
}

// All of it is read even if a line is wrong, so what follows is a command again
bool FtpBoost::ReadList(int line_count)
{
    bool is_list = true;
    std::string line;
    for (int i = 0; i < line_count && m_session.ReadLine(line) && !line.empty(); i++)
    {
        BoostEntry entry;
        is_list = ParseBoostLine(line, entry) && is_list;
        m_entries.push_back(entry);
    }
    return is_list && !m_entries.empty();
}

bool FtpBoost::ReceiveEntries(SOCKET data)
{
    m_buffer.resize(BUFFER_SIZE);
    for (size_t i = 0; i < m_entries.size(); i++)
    {
        if (m_entries[i].is_folder)
        {
            m_folder = ResolveBoostFolder(m_session.Folder(), m_entries[i].name);
            MakeFolders(m_folder);
        }
        else if (!ReceiveFile(data, m_entries[i]))
        {
            return false;
        }
    }
    return true;
}

void FtpBoost::MakeFolders(const std::string &ftp_path)
{
    const std::string path = m_session.XboxPath(ftp_path);
    bool made = !path.empty() && m_server.DriveMap().IsMounted(path[0]);
    size_t end = path.find('\\');
    while (made && end != std::string::npos)
    {
        end = path.find('\\', end + 1);
        const std::string folder = path.substr(0, end);
        made = IsDriveRoot(folder) || FolderExists(folder) || (WhyNotStorable(folder, 0).empty() && MakeFolder(folder));
    }
    m_failed_count += made ? 0 : 1;
}

// Without a way to resume, what isn't whole goes
bool FtpBoost::ReceiveFile(SOCKET data, const BoostEntry &entry)
{
    const std::string path = m_session.XboxPath(ResolveFtpPath(m_folder, entry.name));
    FileStream file;
    const bool is_open =
        !path.empty() && m_server.DriveMap().IsMounted(path[0]) && WhyNotStorable(path, entry.size).empty() && file.Open(path, FileStream::WRITE_NEW);
    bool written = is_open;
    bool is_connected = true;
    unsigned long long left = entry.size;
    while (left > 0 && is_connected)
    {
        const size_t size = ReceiveBlock(data, left);
        is_connected = size > 0;
        written = written && is_connected && file.Write(&m_buffer[0], (DWORD)size);
        left -= size;
    }
    if (is_open && !(file.Close() && written))
    {
        RemoveFile(path);
        written = false;
    }
    m_failed_count += written ? 0 : 1;
    return is_connected;
}

size_t FtpBoost::ReceiveBlock(SOCKET data, unsigned long long size)
{
    const size_t wanted = (size < m_buffer.size()) ? (size_t)size : m_buffer.size();
    size_t filled = 0;
    DWORD last_data = GetTickCount();
    while (filled < wanted && !m_server.IsStopped() && GetTickCount() - last_data < STALL_LIMIT_MS)
    {
        if (!WaitReadable(data, POLL_MS))
        {
            continue;
        }
        const int received = recv(data, &m_buffer[filled], (int)(wanted - filled), 0);
        if (received <= 0)
        {
            return 0;
        }
        filled += received;
        last_data = GetTickCount();
    }
    return (filled == wanted) ? filled : 0;
}
