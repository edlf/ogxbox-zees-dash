#include "ftp_client.h"
#include "file_names.h"
#include "file_order.h"
#include "sockets.h"
#include "text_utils.h"
#include "translation.h"

static const size_t BUFFER_SIZE = 64 * 1024;
static const size_t LINE_MAX = 4096;
static const size_t LIST_SIZE_MAX = 4 * 1024 * 1024;
static const int CODE_NEEDS_PASSWORD = 331;
static const int CODE_PASSIVE = 227;
static const int CODE_FOLDER = 257;
static const int CODE_CLOSING = 421;
static const int CODE_BOOST = 226;
static const int FIRST_ERROR_CODE = 400;
static const char ANONYMOUS_USER[] = "anonymous";
static const char ANONYMOUS_PASSWORD[] = "anonymous@";
static const char PASSWORD_COMMAND[] = "PASS ";

FtpClient::FtpClient(FtpLog &log) : m_log(log), m_watcher(NULL), m_is_passive(true), m_is_utf8(false), m_can_boost(false), m_buffer(BUFFER_SIZE)
{
}

bool FtpClient::Fail(const std::string &problem)
{
    m_problem = problem;
    m_log.Add(problem.empty() ? FTP_LOG_NOTE : FTP_LOG_PROBLEM, problem.empty() ? Translated("Cancelled") : problem);
    return false;
}

bool FtpClient::Drop(const std::string &problem)
{
    m_control.Close();
    m_received.erase();
    return Fail(problem);
}

std::string FtpClient::Encode(const std::string &text) const
{
    return m_is_utf8 ? NameToUtf8(text) : text;
}

std::string FtpClient::Decode(const std::string &text) const
{
    return m_is_utf8 ? NameFromUtf8(text) : text;
}

bool FtpClient::Connect(const RemoteServer &server)
{
    m_server = server;
    return Login();
}

bool FtpClient::Login()
{
    m_received.erase();
    m_is_passive = m_server.is_passive;
    m_is_utf8 = false;
    m_can_boost = false;
    m_log.Add(FTP_LOG_NOTE, Say("Connecting to %1%2", m_server.host, FormatText(Translated(", port %d"), m_server.port)));
    if (!m_control.Open(m_server.host, m_server.port, *m_watcher))
    {
        return Drop(m_control.Problem());
    }
    if (!ReadReply() || !m_reply.IsGood())
    {
        return Drop(m_control.IsOpen() ? Say("The server said: %1", m_reply.text) : m_problem);
    }
    const bool is_anonymous = m_server.user.empty();
    if (!Ask(std::string("USER ") + (is_anonymous ? ANONYMOUS_USER : m_server.user)) ||
        (m_reply.code == CODE_NEEDS_PASSWORD && !Ask(PASSWORD_COMMAND + (is_anonymous ? std::string(ANONYMOUS_PASSWORD) : m_server.password))))
    {
        return false;
    }
    if (!m_reply.IsGood())
    {
        return Drop(Say("The server doesn't let you in: %1", m_reply.text));
    }
    FindFeatures();
    return m_control.IsOpen() && Ask("TYPE I");
}

void FtpClient::FindFeatures()
{
    if (Ask("FEAT") && m_reply.IsGood() && ToLower(m_reply.text).find("utf8") != std::string::npos)
    {
        m_is_utf8 = true;
        Ask("OPTS UTF8 ON");
    }
    // Servers that boost don't claim to be the usual one
    if (m_control.IsOpen() && Ask("SYST") && m_reply.IsGood() && ToLower(m_reply.text).find("unix type:") == std::string::npos)
    {
        m_can_boost = Ask("SITE BOOST SUPPORTED") && m_reply.code == CODE_BOOST;
    }
}

// Nothing waits for a goodbye
class NoPatience : public StopCheck
{
  public:
    bool IsStopped() const
    {
        return true;
    }
};

void FtpClient::Disconnect()
{
    static const char QUIT[] = "QUIT\r\n";
    if (m_control.IsOpen())
    {
        m_control.Send(QUIT, sizeof(QUIT) - 1, NoPatience());
        m_control.Close();
        m_log.Add(FTP_LOG_NOTE, "Disconnected");
    }
}

bool FtpClient::MakeReady()
{
    // Something that comes without a question is mostly a goodbye
    while (m_control.IsOpen() && m_control.HasInput())
    {
        if (!ReadReply() || m_reply.code == CODE_CLOSING)
        {
            m_control.Close();
        }
    }
    return m_control.IsOpen() || Login();
}

bool FtpClient::Ask(const std::string &command)
{
    const bool is_password = command.find(PASSWORD_COMMAND) == 0;
    m_log.Add(FTP_LOG_COMMAND, is_password ? std::string(PASSWORD_COMMAND) + "****" : command);
    const std::string line = Encode(command) + "\r\n";
    if (!m_control.Send(line.data(), (int)line.size(), *m_watcher))
    {
        return Drop(m_control.Problem());
    }
    return ReadReply();
}

bool FtpClient::ReadReply()
{
    FtpReplyReader reader;
    std::string line;
    do
    {
        if (!ReadLine(line))
        {
            return false;
        }
    } while (!reader.Add(line));
    m_reply = reader.Reply();
    m_reply.text = Decode(m_reply.text);
    m_log.Add(m_reply.code < FIRST_ERROR_CODE ? FTP_LOG_REPLY : FTP_LOG_PROBLEM, FormatText("%d ", m_reply.code) + m_reply.text);
    return m_reply.code != 0 || Drop("This isn't an FTP server.");
}

bool FtpClient::ReadLine(std::string &line)
{
    size_t end = m_received.find('\n');
    while (end == std::string::npos)
    {
        char data[512];
        const int received = m_control.Receive(data, sizeof(data), *m_watcher);
        if (received <= 0 || m_received.size() > LINE_MAX)
        {
            return Drop(received < 0 ? m_control.Problem() : Translated("The server closed the connection."));
        }
        m_received.append(data, received);
        end = m_received.find('\n');
    }
    line = Trim(m_received.substr(0, end));
    m_received.erase(0, end + 1);
    return true;
}

bool FtpClient::Execute(const std::string &command)
{
    return MakeReady() && AskSuccessfully(command);
}

bool FtpClient::AskSuccessfully(const std::string &command)
{
    // RNFR's is 350
    return Ask(command) && (m_reply.code < FIRST_ERROR_CODE || Fail(m_reply.text));
}

bool FtpClient::ReadFirstFolder(std::string &folder)
{
    if (!Execute("PWD"))
    {
        return false;
    }
    folder = (m_reply.code == CODE_FOLDER) ? ParseFolderReply(m_reply.text) : "";
    folder = folder.empty() ? "/" : folder;
    return true;
}

// Data connections

bool FtpClient::OpenData(const std::string &command, Connection &data)
{
    if (!MakeReady())
    {
        return false;
    }
    if (m_is_passive)
    {
        if (!Ask("PASV"))
        {
            return false;
        }
        m_is_passive = m_reply.code == CODE_PASSIVE;
    }
    return m_is_passive ? OpenPassive(command, data) : OpenActive(command, data);
}

bool FtpClient::OpenPassive(const std::string &command, Connection &data)
{
    FtpAddress address;
    if (!ParsePassiveReply(m_reply.text, address))
    {
        return Fail(Say("The server's answer makes no sense: %1", m_reply.text));
    }
    // The address in it can be wrong behind a router, the control connection's works
    if (!data.Open(m_control.Address(), address.port, *m_watcher))
    {
        return Drop(data.Problem());
    }
    return AskSuccessfully(command);
}

bool FtpClient::OpenActive(const std::string &command, Connection &data)
{
    const SOCKET listener = OpenListener(0);
    sockaddr_in local;
    int size = sizeof(local);
    FtpAddress address;
    bool is_open = false;
    if (listener == INVALID_SOCKET || getsockname(listener, (sockaddr *)&local, &size) != 0 || !GetOwnAddress(address.ip))
    {
        Fail(Translated("No port is free."));
    }
    else
    {
        address.port = ntohs(local.sin_port);
        is_open =
            AskSuccessfully("PORT " + FormatFtpAddress(address)) && AskSuccessfully(command) && (data.Accept(listener, *m_watcher) || Drop(data.Problem()));
    }
    if (listener != INVALID_SOCKET)
    {
        closesocket(listener);
    }
    return is_open;
}

bool FtpClient::CloseData(Connection &data, bool moved)
{
    data.Close();
    if (m_watcher->IsStopped())
    {
        // The server may still say something about it
        return Drop("");
    }
    const std::string problem = m_problem;
    // Some answer before the data is over
    const bool is_over = m_reply.IsGood() || ReadReply();
    if (!moved)
    {
        m_problem = problem;
        return false;
    }
    return is_over && (m_reply.IsGood() || Fail(m_reply.text));
}

bool FtpClient::ReceiveText(Connection &data, std::string &text)
{
    int received = data.Receive(&m_buffer[0], (int)m_buffer.size(), *m_watcher);
    while (received > 0 && text.size() < LIST_SIZE_MAX)
    {
        text.append(&m_buffer[0], received);
        received = data.Receive(&m_buffer[0], (int)m_buffer.size(), *m_watcher);
    }
    return received >= 0 || Fail(data.Problem());
}

static FILETIME to_file_time(const FtpListEntry &entry)
{
    SYSTEMTIME parts;
    memset(&parts, 0, sizeof(parts));
    parts.wYear = (WORD)entry.year;
    parts.wMonth = (WORD)entry.month;
    parts.wDay = (WORD)entry.day;
    parts.wHour = (WORD)entry.hour;
    parts.wMinute = (WORD)entry.minute;
    FILETIME local = {0, 0};
    FILETIME time = {0, 0};
    if (SystemTimeToFileTime(&parts, &local))
    {
        LocalFileTimeToFileTime(&local, &time);
    }
    return time;
}

static void parse_list(const std::string &text, std::vector<FileEntry> &entries)
{
    SYSTEMTIME now;
    GetLocalTime(&now);
    const FtpListDate today = {now.wYear, now.wMonth};
    size_t start = 0;
    while (start < text.size())
    {
        size_t end = text.find('\n', start);
        end = (end == std::string::npos) ? text.size() : end;
        const size_t line_end = (end > start && text[end - 1] == '\r') ? end - 1 : end;
        FtpListEntry listed;
        if (ParseFtpListLine(text.substr(start, line_end - start), today, listed))
        {
            FileEntry entry;
            entry.name = listed.name;
            entry.is_folder = listed.is_folder;
            entry.size = listed.size;
            entry.modified = to_file_time(listed);
            entry.is_link = listed.is_link;
            entries.push_back(entry);
        }
        start = end + 1;
    }
}

// Its path can have spaces, which LIST takes for options on some servers
bool FtpClient::ListFolder(const std::string &folder, std::vector<FileEntry> &entries)
{
    static const FileOrder BY_NAME = {SORT_BY_NAME, false};
    Connection data;
    std::string text;
    entries.clear();
    if (!Execute("CWD " + folder) || !OpenData("LIST", data))
    {
        return false;
    }
    const bool is_received = ReceiveText(data, text);
    if (!CloseData(data, is_received))
    {
        return false;
    }
    parse_list(Decode(text), entries);
    SortFiles(entries, BY_NAME);
    return true;
}

// The server has to agree first: a file that is there already is emptied
bool FtpClient::Download(const std::string &path, const std::string &target)
{
    Connection data;
    FileStream file;
    if (!OpenData("RETR " + path, data))
    {
        return false;
    }
    const bool is_open = file.Open(target, FileStream::WRITE_NEW) || Fail(DescribeFileError(GetLastError()));
    const bool is_received = CloseData(data, is_open && ReceiveFile(data, file));
    const bool is_saved = file.Close() || (is_received && Fail(DescribeFileError(GetLastError())));
    if (is_open && !(is_received && is_saved))
    {
        // Not a file that looks whole
        RemoveFile(target);
    }
    return is_received && is_saved;
}

// Writes whole buffers: one write for every packet is slow
bool FtpClient::ReceiveFile(Connection &data, FileStream &file)
{
    size_t filled = 0;
    int received = 1;
    while (received > 0)
    {
        received = data.Receive(&m_buffer[filled], (int)(m_buffer.size() - filled), *m_watcher);
        filled += (received > 0) ? received : 0;
        if (filled == m_buffer.size() || (received == 0 && filled > 0))
        {
            if (!file.Write(&m_buffer[0], (DWORD)filled))
            {
                return Fail(DescribeFileError(GetLastError()));
            }
            m_watcher->OnMoved((DWORD)filled);
            filled = 0;
        }
    }
    return received == 0 || Fail(data.Problem());
}

bool FtpClient::Upload(FileStream &file, const std::string &path)
{
    Connection data;
    if (!OpenData("STOR " + path, data))
    {
        return false;
    }
    const bool is_sent = SendFile(file, data);
    return CloseData(data, is_sent);
}

bool FtpClient::OpenBoost(const std::vector<BoostEntry> &entries, Connection &data)
{
    if (!Execute(FormatText("SITE BOOST START UPLOAD %d", (int)entries.size())))
    {
        return false;
    }
    std::string list;
    for (size_t i = 0; i < entries.size(); i++)
    {
        list += Encode(FormatBoostLine(entries[i])) + "\r\n";
    }
    if (!m_control.Send(list.data(), (int)list.size(), *m_watcher))
    {
        return Drop(m_control.Problem());
    }
    if (!ReadReply())
    {
        return false;
    }
    const int port = ParseBoostPort(m_reply.text);
    if (port == 0)
    {
        return Fail(m_reply.text);
    }
    return data.Open(m_control.Address(), port, *m_watcher) || Drop(data.Problem());
}

bool FtpClient::CloseBoost(Connection &data, bool sent)
{
    // The one with the port isn't about the files
    m_reply = FtpReply();
    return CloseData(data, sent);
}

bool FtpClient::SendFile(FileStream &file, Connection &data)
{
    DWORD size = 0;
    do
    {
        if (!file.Read(&m_buffer[0], (DWORD)m_buffer.size(), size))
        {
            return Fail(DescribeFileError(GetLastError()));
        }
        if (size > 0 && !data.Send(&m_buffer[0], (int)size, *m_watcher))
        {
            return Fail(data.Problem());
        }
        m_watcher->OnMoved(size);
    } while (size > 0 && !m_watcher->IsStopped());
    return !m_watcher->IsStopped();
}
