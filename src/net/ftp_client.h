#ifndef FTP_CLIENT_H_
#define FTP_CLIENT_H_

#include "boost_list.h"
#include "connection.h"
#include "file_stream.h"
#include "files.h"
#include "ftp_log.h"
#include "ftp_replies.h"
#include "remote_servers.h"
#include <vector>

// Who waits for the client
class FtpWatcher : public StopCheck
{
  public:
    // Of a file, in either direction
    virtual void OnMoved(DWORD bytes) = 0;
};

// A connection to another FTP server, for one thread at a time. Paths are the
// server's. What returns false leaves why in Problem(), empty if it was stopped.
class FtpClient
{
  public:
    explicit FtpClient(FtpLog &log);

    // For everything after it
    void SetWatcher(FtpWatcher &watcher)
    {
        m_watcher = &watcher;
    }

    bool Connect(const RemoteServer &server);
    void Disconnect();
    const RemoteServer &Server() const
    {
        return m_server;
    }

    // These connect again if the server closed the connection meanwhile

    // Where the server starts
    bool ReadFirstFolder(std::string &folder);
    bool ListFolder(const std::string &folder, std::vector<FileEntry> &entries);
    // False too if the server says no
    bool Execute(const std::string &command);
    // Everything of file
    bool Upload(FileStream &file, const std::string &path);
    // To a file. One that is there already stays if the server doesn't send any.
    bool Download(const std::string &path, const std::string &target);

    // The server takes whole folders over one connection
    bool CanBoost() const
    {
        return m_can_boost;
    }
    // After it the contents of all files go to data, one after the other
    bool OpenBoost(const std::vector<BoostEntry> &entries, Connection &data);
    bool CloseBoost(Connection &data, bool sent);

    const std::string &Problem() const
    {
        return m_problem;
    }
    // To the last command
    const std::string &Answer() const
    {
        return m_reply.text;
    }

  private:
    FtpClient(const FtpClient &);
    FtpClient &operator=(const FtpClient &);

    bool Login();
    void FindFeatures();
    // Connects again if that is needed
    bool MakeReady();
    // Sends it and reads the reply, whatever it is
    bool Ask(const std::string &command);
    // False for an error reply too
    bool AskSuccessfully(const std::string &command);
    bool ReadReply();
    bool ReadLine(std::string &line);

    // Starts a command that sends or receives data
    bool OpenData(const std::string &command, Connection &data);
    bool OpenPassive(const std::string &command, Connection &data);
    bool OpenActive(const std::string &command, Connection &data);
    // Closes data and reads how it went. moved: it was all sent or received.
    bool CloseData(Connection &data, bool moved);
    bool ReceiveText(Connection &data, std::string &text);
    bool ReceiveFile(Connection &data, FileStream &file);
    bool SendFile(FileStream &file, Connection &data);

    std::string Encode(const std::string &text) const;
    std::string Decode(const std::string &text) const;
    // Always false
    bool Fail(const std::string &problem);
    // The connection can't be used any more. Always false.
    bool Drop(const std::string &problem);

    FtpLog &m_log;
    FtpWatcher *m_watcher;
    RemoteServer m_server;
    Connection m_control;
    std::string m_received; // Read but not a whole line yet
    FtpReply m_reply;
    std::string m_problem;
    bool m_is_passive;
    bool m_is_utf8;
    bool m_can_boost;
    std::vector<char> m_buffer;
};

#endif // FTP_CLIENT_H_
