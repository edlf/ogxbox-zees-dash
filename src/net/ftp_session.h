#ifndef FTP_SESSION_H_
#define FTP_SESSION_H_

#include "ftp_protocol.h"
#include "file_stream.h"
#include "ftp_data_port.h"
#include "ftp_server.h"
#include <string>
#include <vector>

// One FTP client, on its own thread
class FtpSession
{
  public:
    FtpSession(FtpServer &server, SOCKET control);
    ~FtpSession();

    // Until the client leaves, stays idle too long or the server stops
    void Run();

    void Reply(const std::string &text);
    // The Xbox path argument means, empty (and a reply sent) if there is none
    std::string NeedPath(const std::string &argument);
    // With names the hard disk can store, if that is wanted
    std::string XboxPath(const std::string &ftp_path) const;
    // False when the connection is over
    bool ReadLine(std::string &line);
    // The current one, an FTP path
    const std::string &Folder() const
    {
        return m_folder;
    }

  private:
    typedef void (FtpSession::*Handler)(const std::string &argument);
    struct CommandEntry
    {
        const char *verb;
        bool needs_login;
        Handler handler;
    };
    static const CommandEntry COMMANDS[];

    FtpSession(const FtpSession &);
    FtpSession &operator=(const FtpSession &);

    void Execute(const FtpCommand &command);

    void HandleUser(const std::string &argument);
    void HandlePass(const std::string &argument);
    void HandleQuit(const std::string &argument);
    void HandleNoop(const std::string &argument);
    void HandleSyst(const std::string &argument);
    void HandleFeat(const std::string &argument);
    void HandleType(const std::string &argument);
    void HandlePwd(const std::string &argument);
    void HandleCwd(const std::string &argument);
    void HandleCdup(const std::string &argument);
    void HandlePasv(const std::string &argument);
    void HandlePort(const std::string &argument);
    void HandleList(const std::string &argument);
    void HandleNlst(const std::string &argument);
    void HandleRest(const std::string &argument);
    void HandleRetr(const std::string &argument);
    void HandleStor(const std::string &argument);
    void HandleAppe(const std::string &argument);
    void HandleSize(const std::string &argument);
    void HandleDele(const std::string &argument);
    void HandleRmd(const std::string &argument);
    void HandleMkd(const std::string &argument);
    void HandleRnfr(const std::string &argument);
    void HandleRnto(const std::string &argument);
    void HandleSite(const std::string &argument);
    void HandleAbor(const std::string &argument);
    void HandleHelp(const std::string &argument);
    void HandleSprt(const std::string &argument);

    // Like NeedPath(), for something about to be created: the drive must be able to hold its name
    std::string NeedNewPath(const std::string &argument);
    bool ListEntries(const std::string &ftp_path, std::vector<FtpListEntry> &entries) const;
    void SendList(const std::string &argument, bool names_only);

    SOCKET OpenData();
    void Receive(const std::string &argument, bool append);
    bool ReceiveInto(SOCKET data, FileStream &file, std::string &error);
    bool ReceiveBlocks(SOCKET data, FileStream &file, size_t &filled, std::string &error);
    bool SendFrom(FileStream &file, SOCKET data);

    FtpServer &m_server;
    SOCKET m_control;
    std::string m_received; // Read but not a whole line yet
    bool m_open;
    bool m_logged_in;
    int m_failed_logins;
    std::string m_user;
    std::string m_folder; // An FTP path
    std::string m_rename_from;
    unsigned long long m_restart;
    FtpDataPort m_data;
    std::vector<char> m_buffer;
};

#endif // FTP_SESSION_H_
