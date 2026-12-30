#include "ftp_site.h"
#include "array_length.h"
#include "file_stream.h"
#include "files.h"
#include "ftp_boost.h"
#include "ftp_game_list.h"
#include "ftp_session.h"
#include "md5.h"
#include "path_utils.h"
#include "text_utils.h"
#include "xbe_edit.h"
#include "xbe_editing.h"
#include <crtdbg.h>

static const size_t READ_SIZE = 64 * 1024;
static const unsigned long long MEGABYTE = 1024 * 1024;
static const char START_UPLOAD[] = "START UPLOAD ";

const FtpSite::Command FtpSite::COMMANDS[] = {
    {"EXEC", &FtpSite::HandleExec},
    {"LAUNCH", &FtpSite::HandleExec},
    {"FREESPACE", &FtpSite::HandleFreeSpace},
    {"DRIVESTAT", &FtpSite::HandleDriveStat},
    {"MD5", &FtpSite::HandleMd5},
    {"XBERENAME", &FtpSite::HandleXbeRename},
    {"BOOST", &FtpSite::HandleBoost},
    {"TITLES", &FtpSite::HandleTitles},
    {"TITLEIMAGE", &FtpSite::HandleTitleImage},
    {"MAKE_FILE_TREE", &FtpSite::HandleFileTree},
#ifdef DASH_TEST_HOOKS
    {"MEMORY", &FtpSite::HandleMemory},
#endif
};

const FtpSite::Request FtpSite::REQUESTS[] = {
    {"REBOOT", REMOTE_REBOOT},
    {"RESTART", REMOTE_REBOOT},
    {"RESET", REMOTE_DASHBOARD},
    {"SHUTDOWN", REMOTE_SHUTDOWN},
    {"POWERCYCLE", REMOTE_POWER_CYCLE},
    {"TRAYOPEN", REMOTE_TRAY_OPEN},
    {"EJECT", REMOTE_TRAY_OPEN},
    {"TRAYCLOSE", REMOTE_TRAY_CLOSE},
    {"FTPRESET", REMOTE_FTP_RESET},
    {"FTPSTOP", REMOTE_FTP_STOP},
    {"NETRESET", REMOTE_NET_RESET},
#ifdef DASH_TEST_HOOKS
    {"PRESS", REMOTE_TEST_PRESS},
    {"SCREENSHOT", REMOTE_TEST_SCREENSHOT},
#endif
};

void FtpSite::Execute(const std::string &argument)
{
    const FtpCommand command = ParseFtpCommand(Trim(argument));
    for (size_t i = 0; i < ArrayLength(COMMANDS); i++)
    {
        if (command.verb == COMMANDS[i].name)
        {
            (this->*COMMANDS[i].handler)(Trim(command.argument));
            return;
        }
    }
    for (size_t i = 0; i < ArrayLength(REQUESTS); i++)
    {
        if (command.verb == REQUESTS[i].name)
        {
            Post(REQUESTS[i].kind, command.argument);
            return;
        }
    }
    m_session.Reply("502 Command not implemented.");
}

std::string FtpSite::Names()
{
    std::string names;
    for (size_t i = 0; i < ArrayLength(COMMANDS); i++)
    {
        names += std::string(names.empty() ? "" : ", ") + COMMANDS[i].name;
    }
    for (size_t i = 0; i < ArrayLength(REQUESTS); i++)
    {
        names += std::string(", ") + REQUESTS[i].name;
    }
    return names;
}

void FtpSite::Post(RemoteRequestKind kind, const std::string &argument)
{
    RemoteRequest request;
    request.kind = kind;
    request.argument = argument;
    m_session.Reply(m_server.Requests().Post(request) ? "200 OK." : "450 Busy, try again.");
}

void FtpSite::HandleExec(const std::string &argument)
{
    const std::string path = m_session.NeedPath(argument);
    if (path.empty())
    {
        return;
    }
    if (!FileExists(path) || ExtensionOf(path) != "xbe")
    {
        m_session.Reply("550 That isn't an xbe.");
        return;
    }
    Post(REMOTE_LAUNCH, path);
}

void FtpSite::HandleFreeSpace(const std::string &argument)
{
    const std::string path = m_session.NeedPath(argument.empty() ? "" : ResolveFtpPath("/", argument));
    if (!path.empty())
    {
        m_session.Reply(FormatText("220 %I64u", m_server.DriveMap().Space(path[0]).free));
    }
}

void FtpSite::HandleMemory(const std::string &)
{
    MEMORYSTATUS memory;
    GlobalMemoryStatus(&memory);
    _CrtMemState blocks = {};
    _CrtMemCheckpoint(&blocks);
    m_session.Reply(FormatText("200 %u free %u allocated", (unsigned int)memory.dwAvailPhys, (unsigned int)blocks.lSizes[_NORMAL_BLOCK]));
}

void FtpSite::HandleDriveStat(const std::string &)
{
    const std::string letters = m_server.DriveMap().MountedLetters();
    std::string text = "200-Megabytes used, free and in total:\r\n";
    for (size_t i = 0; i < letters.size(); i++)
    {
        const DriveSpace space = m_server.DriveMap().Space(letters[i]);
        text += " " + DriveName(letters[i]) +
                FormatText(": %I64u/%I64u/%I64u\r\n", (space.total - space.free) / MEGABYTE, space.free / MEGABYTE, space.total / MEGABYTE);
    }
    m_session.Reply(text + "200 End.");
}

void FtpSite::HandleMd5(const std::string &argument)
{
    const std::string path = m_session.NeedPath(argument);
    if (path.empty())
    {
        return;
    }
    FileStream file;
    std::vector<char> buffer(READ_SIZE);
    Md5 md5;
    DWORD read = 0;
    bool readable = file.Open(path, FileStream::READ);
    do
    {
        readable = readable && file.Read(&buffer[0], (DWORD)buffer.size(), read);
        md5.Add(&buffer[0], readable ? read : 0);
    } while (readable && read > 0 && !m_server.IsStopped());
    if (readable && read > 0)
    {
        m_session.Reply("426 The server is stopping.");
        return;
    }
    m_session.Reply(readable ? "200 " + md5.HexDigest() : "550 " + DescribeFileError(GetLastError()));
}

void FtpSite::HandleXbeRename(const std::string &argument)
{
    std::string file;
    std::string title;
    if (!SplitQuotedPath(argument, file, title) || title.empty())
    {
        m_session.Reply("501 It needs \"path\" and the new title.");
        return;
    }
    const std::string path = m_session.NeedPath(file);
    if (path.empty())
    {
        return;
    }
    if (ExtensionOf(path) != "xbe" || title.size() > XBE_TITLE_MAX)
    {
        m_session.Reply(FormatText("550 That isn't an xbe, or the title has more than %d characters.", (int)XBE_TITLE_MAX));
        return;
    }
    m_session.Reply(WriteXbeTitle(path, title) ? "200 OK." : "550 " + DescribeFileError(GetLastError()));
}

void FtpSite::HandleTitles(const std::string &argument)
{
    const std::string folder = m_session.NeedPath(argument);
    if (!folder.empty())
    {
        FtpGameList(m_session, m_server).SendGames(folder);
    }
}

void FtpSite::HandleTitleImage(const std::string &)
{
    FtpGameList(m_session, m_server).TellPictures();
}

void FtpSite::HandleFileTree(const std::string &argument)
{
    const std::string folder = m_session.NeedPath(argument);
    if (!folder.empty())
    {
        FtpGameList(m_session, m_server).WriteTree(folder);
    }
}

void FtpSite::HandleBoost(const std::string &argument)
{
    if (!m_server.Settings().allow_boost)
    {
        m_session.Reply("502 Boost mode is off.");
    }
    else if (EqualsIgnoreCase(argument, "SUPPORTED"))
    {
        m_session.Reply("226 Boost mode OK");
    }
    else if (EqualsIgnoreCase(argument.substr(0, sizeof(START_UPLOAD) - 1), START_UPLOAD))
    {
        FtpBoost(m_session, m_server).Upload(ParseInt(argument.substr(sizeof(START_UPLOAD) - 1), 0, 0, INT_MAX));
    }
    else
    {
        m_session.Reply("502 Command not implemented.");
    }
}
