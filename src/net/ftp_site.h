#ifndef FTP_SITE_H_
#define FTP_SITE_H_

#include "ftp_server.h"
#include <string>

class FtpSession;

// What only this dashboard's FTP server has: the SITE commands
class FtpSite
{
  public:
    FtpSite(FtpSession &session, FtpServer &server) : m_session(session), m_server(server)
    {
    }
    // Always replies
    void Execute(const std::string &argument);
    // "EXEC, MD5"
    static std::string Names();

  private:
    typedef void (FtpSite::*Handler)(const std::string &argument);
    struct Command
    {
        const char *name;
        Handler handler;
    };
    // Those the main thread does
    struct Request
    {
        const char *name;
        RemoteRequestKind kind;
    };
    static const Command COMMANDS[];
    static const Request REQUESTS[];

    FtpSite(const FtpSite &);
    FtpSite &operator=(const FtpSite &);

    void Post(RemoteRequestKind kind, const std::string &argument);
    void HandleExec(const std::string &argument);
    void HandleFreeSpace(const std::string &argument);
    void HandleDriveStat(const std::string &argument);
    void HandleMd5(const std::string &argument);
    void HandleXbeRename(const std::string &argument);
    void HandleTitles(const std::string &argument);
    void HandleTitleImage(const std::string &argument);
    void HandleFileTree(const std::string &argument);
    void HandleBoost(const std::string &argument);
    // For the emulator checks, in test builds
    void HandleMemory(const std::string &argument);

    FtpSession &m_session;
    FtpServer &m_server;
};

#endif // FTP_SITE_H_
