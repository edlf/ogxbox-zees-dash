#include "ftp_session.h"
#include "array_length.h"
#include "data_disc.h"
#include "fatx_names.h"
#include "files.h"
#include "ftp_site.h"
#include "path_utils.h"
#include "sockets.h"
#include "text_utils.h"
#include "version.h"
#include <string.h>

static const DWORD POLL_MS = 250;
static const DWORD IDLE_LIMIT_MS = 5 * 60 * 1000;
static const DWORD DATA_STALL_LIMIT_MS = 60 * 1000;
static const int MAX_FAILED_LOGINS = 3;
static const size_t MAX_LINE = 1024;
static const size_t HELP_COLUMNS = 10;
static const char PLAIN_SYSTEM[] = "UNIX Type: L8";
// Clients that can boost look for the name
static const char BOOST_SYSTEM[] = "UNIX emulated by [" PROGRAM_NAME "] Avalaunch 0.47.5";
static const size_t TRANSFER_BUFFER_SIZE = 64 * 1024;

const FtpSession::CommandEntry FtpSession::COMMANDS[] = {
    {"USER", false, &FtpSession::HandleUser},
    {"PASS", false, &FtpSession::HandlePass},
    {"QUIT", false, &FtpSession::HandleQuit},
    {"NOOP", false, &FtpSession::HandleNoop},
    {"SYST", false, &FtpSession::HandleSyst},
    {"FEAT", false, &FtpSession::HandleFeat},
    {"HELP", false, &FtpSession::HandleHelp},
    {"TYPE", true, &FtpSession::HandleType},
    {"PWD", true, &FtpSession::HandlePwd},
    {"XPWD", true, &FtpSession::HandlePwd},
    {"CWD", true, &FtpSession::HandleCwd},
    {"XCWD", true, &FtpSession::HandleCwd},
    {"CDUP", true, &FtpSession::HandleCdup},
    {"XCUP", true, &FtpSession::HandleCdup},
    {"PASV", true, &FtpSession::HandlePasv},
    {"PORT", true, &FtpSession::HandlePort},
    {"LIST", true, &FtpSession::HandleList},
    {"NLST", true, &FtpSession::HandleNlst},
    {"REST", true, &FtpSession::HandleRest},
    {"RETR", true, &FtpSession::HandleRetr},
    {"SIZE", true, &FtpSession::HandleSize},
    {"ABOR", true, &FtpSession::HandleAbor},
    {"STOR", true, &FtpSession::HandleStor},
    {"APPE", true, &FtpSession::HandleAppe},
    {"DELE", true, &FtpSession::HandleDele},
    {"RMD", true, &FtpSession::HandleRmd},
    {"XRMD", true, &FtpSession::HandleRmd},
    {"MKD", true, &FtpSession::HandleMkd},
    {"XMKD", true, &FtpSession::HandleMkd},
    {"RNFR", true, &FtpSession::HandleRnfr},
    {"RNTO", true, &FtpSession::HandleRnto},
    {"SITE", true, &FtpSession::HandleSite},
    {"SPRT", true, &FtpSession::HandleSprt},
};

FtpSession::FtpSession(FtpServer &server, SOCKET control)
    : m_server(server), m_control(control), m_open(true), m_logged_in(false), m_failed_logins(0), m_folder("/"), m_restart(0), m_data(server),
      m_buffer(TRANSFER_BUFFER_SIZE)
{
}

FtpSession::~FtpSession()
{
    shutdown(m_control, SD_BOTH);
    closesocket(m_control);
}

void FtpSession::Run()
{
    Reply("220 " PROGRAM_NAME " FTP server ready.");
    std::string line;
    while (m_open && ReadLine(line))
    {
        Execute(ParseFtpCommand(line));
    }
}

void FtpSession::Reply(const std::string &text)
{
    if (!SocketWriter(m_control, m_server).Write(text + "\r\n"))
    {
        m_open = false;
    }
}

bool FtpSession::ReadLine(std::string &line)
{
    const DWORD start = GetTickCount();
    size_t end = m_received.find('\n');
    while (end == std::string::npos)
    {
        if (m_server.IsStopped() || GetTickCount() - start > IDLE_LIMIT_MS || m_received.size() > MAX_LINE)
        {
            Reply("421 Closing the connection.");
            return false;
        }
        if (WaitReadable(m_control, POLL_MS))
        {
            char data[512];
            const int size = recv(m_control, data, sizeof(data), 0);
            if (size <= 0)
            {
                return false;
            }
            m_received.append(data, size);
            end = m_received.find('\n');
        }
    }
    line = m_received.substr(0, end);
    m_received.erase(0, end + 1);
    if (!line.empty() && line[line.size() - 1] == '\r')
    {
        line.erase(line.size() - 1);
    }
    return true;
}

void FtpSession::Execute(const FtpCommand &command)
{
    for (size_t i = 0; i < ArrayLength(COMMANDS); i++)
    {
        if (command.verb != COMMANDS[i].verb)
        {
            continue;
        }
        if (COMMANDS[i].needs_login && !m_logged_in)
        {
            Reply("530 Please log in with USER and PASS.");
        }
        else
        {
            (this->*COMMANDS[i].handler)(command.argument);
        }
        return;
    }
    Reply("502 Command not implemented.");
}

void FtpSession::HandleUser(const std::string &argument)
{
    m_user = argument;
    m_logged_in = false;
    Reply("331 Password required.");
}

// The user name in any case, the password exactly
void FtpSession::HandlePass(const std::string &argument)
{
    const FtpSettings &settings = m_server.Settings();
    m_logged_in = EqualsIgnoreCase(m_user, settings.user) && argument == settings.password;
    if (m_logged_in)
    {
        m_failed_logins = 0;
        Reply("230 " + settings.greeting);
        return;
    }
    m_failed_logins++;
    Reply("530 Login incorrect.");
    m_open = m_open && m_failed_logins < MAX_FAILED_LOGINS;
}

void FtpSession::HandleQuit(const std::string &)
{
    Reply("221 Bye.");
    m_open = false;
}

void FtpSession::HandleNoop(const std::string &)
{
    Reply("200 OK.");
}

void FtpSession::HandleSyst(const std::string &)
{
    const FtpSettings &settings = m_server.Settings();
    const std::string automatic = settings.allow_boost ? BOOST_SYSTEM : PLAIN_SYSTEM;
    Reply("215 " + (settings.system.empty() ? automatic : settings.system));
}

void FtpSession::HandleFeat(const std::string &)
{
    Reply("211-Features:\r\n SIZE\r\n REST STREAM\r\n PASV\r\n211 End");
}

// Every transfer is binary
void FtpSession::HandleType(const std::string &argument)
{
    Reply("200 Type set to " + argument + ".");
}

void FtpSession::HandleAbor(const std::string &)
{
    m_data.Close();
    Reply("226 Nothing to abort.");
}

void FtpSession::HandlePwd(const std::string &)
{
    Reply("257 " + QuoteFtpPath(m_folder) + " is the current folder.");
}

void FtpSession::HandleCwd(const std::string &argument)
{
    const std::string folder = ResolveFtpPath(m_folder, argument);
    const std::string path = XboxPath(folder);
    const bool exists = (folder == "/") || (!path.empty() && m_server.DriveMap().IsMounted(path[0]) && (IsDriveRoot(path) || FolderExists(path)));
    if (!exists)
    {
        Reply("550 There is no such folder.");
        return;
    }
    m_folder = folder;
    Reply("250 " + QuoteFtpPath(m_folder) + " is the current folder.");
}

void FtpSession::HandleCdup(const std::string &)
{
    HandleCwd("..");
}

std::string FtpSession::XboxPath(const std::string &ftp_path) const
{
    const std::string path = FtpToXboxPath(ftp_path);
    const bool is_on_xbox_drive = !IsUsbPath(path) && !IsOnDataDisc(path);
    return (m_server.Settings().fixes_names && is_on_xbox_drive) ? MakeFatxPath(path) : path;
}

std::string FtpSession::NeedPath(const std::string &argument)
{
    const std::string path = XboxPath(ResolveFtpPath(m_folder, argument));
    if (argument.empty() || path.empty() || !m_server.DriveMap().IsMounted(path[0]))
    {
        Reply("550 There is no such file or folder.");
        return "";
    }
    return path;
}

std::string FtpSession::NeedNewPath(const std::string &argument)
{
    const std::string path = NeedPath(argument);
    const std::string problem = path.empty() ? "" : WhyNotStorable(path, 0);
    if (!problem.empty())
    {
        Reply("553 " + problem);
        return "";
    }
    return path;
}

void FtpSession::HandleSize(const std::string &argument)
{
    const std::string path = NeedPath(argument);
    if (path.empty())
    {
        return;
    }
    FileEntry entry;
    if (!FindItem(path, entry) || entry.is_folder)
    {
        Reply("550 There is no such file.");
        return;
    }
    Reply(FormatText("213 %I64u", entry.size));
}

void FtpSession::HandleDele(const std::string &argument)
{
    const std::string path = NeedPath(argument);
    if (!path.empty())
    {
        Reply(RemoveFile(path) ? "250 Deleted." : "550 " + DescribeFileError(GetLastError()));
    }
}

// Only empty folders: clients delete what is inside themselves
void FtpSession::HandleRmd(const std::string &argument)
{
    const std::string path = NeedPath(argument);
    if (!path.empty())
    {
        Reply(RemoveEmptyFolder(path) ? "250 Deleted." : "550 " + DescribeFileError(GetLastError()));
    }
}

void FtpSession::HandleMkd(const std::string &argument)
{
    const std::string path = NeedNewPath(argument);
    if (!path.empty())
    {
        const std::string created = QuoteFtpPath(ResolveFtpPath(m_folder, argument + "/../" + FileNameOf(path)));
        Reply(MakeFolder(path) ? "257 " + created + " created." : "550 " + DescribeFileError(GetLastError()));
    }
}

void FtpSession::HandleRnfr(const std::string &argument)
{
    m_rename_from = NeedPath(argument);
    if (!m_rename_from.empty())
    {
        Reply("350 Now the new name.");
    }
}

void FtpSession::HandleRnto(const std::string &argument)
{
    if (m_rename_from.empty())
    {
        Reply("503 RNFR comes first.");
        return;
    }
    const std::string path = NeedNewPath(argument);
    if (!path.empty())
    {
        Reply(RenameItem(m_rename_from, path) ? "250 Renamed." : "550 " + DescribeFileError(GetLastError()));
    }
    m_rename_from.erase();
}

void FtpSession::HandleRest(const std::string &argument)
{
    if (ParseFtpOffset(argument, m_restart))
    {
        Reply("350 The next transfer starts there.");
    }
    else
    {
        Reply("501 That isn't a number.");
    }
}

// Listing

static FtpListEntry list_entry(const std::string &name, bool is_folder, unsigned long long size, const FILETIME &modified)
{
    FILETIME local;
    SYSTEMTIME time;
    memset(&time, 0, sizeof(time));
    if (FileTimeToLocalFileTime(&modified, &local))
    {
        FileTimeToSystemTime(&local, &time);
    }
    FtpListEntry entry = {name, is_folder, size, time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute};
    return entry;
}

bool FtpSession::ListEntries(const std::string &ftp_path, std::vector<FtpListEntry> &entries) const
{
    if (ftp_path == "/")
    {
        FILETIME now;
        GetSystemTimeAsFileTime(&now);
        const std::string letters = m_server.DriveMap().MountedLetters();
        for (size_t i = 0; i < letters.size(); i++)
        {
            entries.push_back(list_entry(DriveName(letters[i]), true, 0, now));
        }
        return true;
    }

    const std::string path = XboxPath(ftp_path);
    std::vector<FileEntry> files;
    if (path.empty() || !m_server.DriveMap().IsMounted(path[0]) || !ListFolder(path, files))
    {
        return false;
    }
    for (size_t i = 0; i < files.size(); i++)
    {
        entries.push_back(list_entry(files[i].name, files[i].is_folder, files[i].size, files[i].modified));
    }
    return true;
}

void FtpSession::HandleList(const std::string &argument)
{
    SendList(argument, false);
}

void FtpSession::HandleNlst(const std::string &argument)
{
    SendList(argument, true);
}

// Clients put ls options first ("LIST -la")
void FtpSession::SendList(const std::string &argument, bool names_only)
{
    std::string folder = Trim(argument);
    while (!folder.empty() && folder[0] == '-')
    {
        const size_t space = folder.find(' ');
        folder = (space == std::string::npos) ? "" : Trim(folder.substr(space));
    }

    std::vector<FtpListEntry> entries;
    const std::string ftp_path = ResolveFtpPath(m_folder, folder);
    SetLastError(ERROR_SUCCESS);
    if (!ListEntries(ftp_path, entries))
    {
        const DWORD error = GetLastError();
        m_data.Close();
        Reply("550 " + (error == ERROR_NOT_READY ? DescribeFolderError(FtpToXboxPath(ftp_path), error) : "The folder can't be read."));
        return;
    }
    SYSTEMTIME now;
    GetLocalTime(&now);
    std::string text;
    for (size_t i = 0; i < entries.size(); i++)
    {
        text += names_only ? entries[i].name + "\r\n" : FormatFtpListLine(entries[i], now.wYear);
    }

    const SOCKET data = OpenData();
    if (data == INVALID_SOCKET)
    {
        return;
    }
    const bool sent = SocketWriter(data, m_server).Write(text);
    shutdown(data, SD_SEND);
    closesocket(data);
    Reply(sent ? "226 Done." : "426 The connection broke.");
}

// Data connections

void FtpSession::HandlePasv(const std::string &)
{
    FtpAddress address;
    address.port = (unsigned short)m_data.Listen();
    if (address.port == 0 || !GetOwnAddress(address.ip))
    {
        m_data.Close();
        Reply("425 No port is free.");
        return;
    }
    Reply("227 Entering passive mode (" + FormatFtpAddress(address) + ").");
}

// Only back to the client itself: the Xbox isn't for reaching other machines
void FtpSession::HandlePort(const std::string &argument)
{
    m_data.Close();
    sockaddr_in peer;
    int size = sizeof(peer);
    FtpAddress address;
    if (!ParseFtpAddress(argument, address) || getpeername(m_control, (sockaddr *)&peer, &size) != 0)
    {
        Reply("501 That isn't an address.");
        return;
    }
    static const unsigned char any[4] = {0, 0, 0, 0};
    if (memcmp(address.ip, any, 4) != 0 && memcmp(address.ip, &peer.sin_addr, 4) != 0)
    {
        Reply("504 Only your own address works.");
        return;
    }
    memcpy(address.ip, &peer.sin_addr, 4);
    m_data.UseClient(address);
    Reply("200 OK.");
}

// Replies either way; INVALID_SOCKET if there is no connection
SOCKET FtpSession::OpenData()
{
    if (!m_data.IsReady())
    {
        Reply("425 PASV or PORT comes first.");
        return INVALID_SOCKET;
    }
    Reply("150 Opening the data connection.");
    const SOCKET data = m_data.Open();
    if (data == INVALID_SOCKET)
    {
        Reply("425 There was no data connection.");
    }
    return data;
}

// Transfers

void FtpSession::HandleRetr(const std::string &argument)
{
    const unsigned long long offset = m_restart;
    m_restart = 0;
    const std::string path = NeedPath(argument);
    if (path.empty())
    {
        return;
    }
    FileStream file;
    if (!file.Open(path, FileStream::READ) || !file.Seek(offset))
    {
        Reply("550 " + DescribeFileError(GetLastError()));
    }
    else
    {
        const SOCKET data = OpenData();
        if (data != INVALID_SOCKET)
        {
            m_server.BeginTransfer(FTP_SENDING);
            const bool sent = SendFrom(file, data);
            m_server.EndTransfer(FTP_SENDING);
            shutdown(data, SD_SEND);
            closesocket(data);
            Reply(sent ? "226 Done." : "426 The transfer broke off.");
        }
    }
}

bool FtpSession::SendFrom(FileStream &file, SOCKET data)
{
    SocketWriter writer(data, m_server);
    while (!m_server.IsStopped())
    {
        DWORD read = 0;
        if (!file.Read(&m_buffer[0], (DWORD)m_buffer.size(), read))
        {
            return false;
        }
        if (read == 0)
        {
            return true;
        }
        if (!writer.Write(&m_buffer[0], (int)read))
        {
            return false;
        }
    }
    return false;
}

void FtpSession::HandleStor(const std::string &argument)
{
    Receive(argument, false);
    m_restart = 0;
}

void FtpSession::HandleAppe(const std::string &argument)
{
    Receive(argument, true);
    m_restart = 0;
}

static std::string describe_new_name(const std::string &argument, const std::string &path)
{
    const std::string name = argument.substr(argument.find_last_of("/\\") + 1);
    return (name == FileNameOf(path)) ? "" : " Its name is now \"" + FileNameOf(path) + "\".";
}

// What arrived stays when it breaks off, so the client can resume
void FtpSession::Receive(const std::string &argument, bool append)
{
    const std::string path = NeedNewPath(argument);
    if (path.empty())
    {
        return;
    }
    const bool keeps_old = append || m_restart != 0;
    FileStream file;
    if (!file.Open(path, keeps_old ? FileStream::WRITE_KEEP : FileStream::WRITE_NEW))
    {
        Reply("550 " + DescribeFileError(GetLastError()));
        return;
    }
    if (!file.Seek(append ? file.Size() : m_restart))
    {
        Reply("550 " + DescribeFileError(GetLastError()));
    }
    else
    {
        const SOCKET data = OpenData();
        if (data != INVALID_SOCKET)
        {
            std::string error;
            m_server.BeginTransfer(FTP_RECEIVING);
            const bool received = ReceiveInto(data, file, error);
            m_server.EndTransfer(FTP_RECEIVING);
            closesocket(data);
            const bool saved = file.Close();
            Reply(received && !saved ? "452 " + DescribeFileError(GetLastError()) : received ? "226 Done." + describe_new_name(argument, path) : error);
        }
    }
}

// Writes whole buffers: one write for every packet is slow
bool FtpSession::ReceiveInto(SOCKET data, FileStream &file, std::string &error)
{
    size_t filled = 0;
    const bool complete = ReceiveBlocks(data, file, filled, error);
    if (!error.empty())
    {
        return false;
    }
    if ((filled > 0 && !file.Write(&m_buffer[0], (DWORD)filled)) || (complete && !file.Truncate()))
    {
        error = "452 " + DescribeFileError(GetLastError());
        return false;
    }
    error = complete ? "" : "426 The transfer broke off.";
    return complete;
}

// True once the client has sent everything. filled is what isn't written yet;
// error is only for the disk.
bool FtpSession::ReceiveBlocks(SOCKET data, FileStream &file, size_t &filled, std::string &error)
{
    DWORD last_data = GetTickCount();
    while (!m_server.IsStopped() && GetTickCount() - last_data < DATA_STALL_LIMIT_MS)
    {
        if (!WaitReadable(data, POLL_MS))
        {
            continue;
        }
        const int size = recv(data, &m_buffer[filled], (int)(m_buffer.size() - filled), 0);
        if (size <= 0)
        {
            return size == 0;
        }
        filled += size;
        if (filled == m_buffer.size())
        {
            if (!file.Write(&m_buffer[0], (DWORD)filled))
            {
                error = "452 " + DescribeFileError(GetLastError());
                return false;
            }
            filled = 0;
        }
        last_data = GetTickCount();
    }
    return false;
}

// Others

void FtpSession::HandleSite(const std::string &argument)
{
    FtpSite(*this, m_server).Execute(argument);
}

// "SPRT BOOST" asks for the same as "SITE BOOST SUPPORTED"
void FtpSession::HandleSprt(const std::string &argument)
{
    FtpSite(*this, m_server).Execute(argument + " SUPPORTED");
}

void FtpSession::HandleHelp(const std::string &)
{
    std::string text = "214-These commands work:\r\n";
    for (size_t i = 0; i < ArrayLength(COMMANDS); i++)
    {
        text += std::string(i % HELP_COLUMNS == 0 ? " " : ", ") + COMMANDS[i].verb + ((i + 1) % HELP_COLUMNS == 0 ? "\r\n" : "");
    }
    Reply(text + "\r\n SITE: " + FtpSite::Names() + "\r\n214 End.");
}
