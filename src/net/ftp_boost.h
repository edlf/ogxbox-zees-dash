#ifndef FTP_BOOST_H_
#define FTP_BOOST_H_

#include "boost_list.h"
#include "file_stream.h"
#include "ftp_data_port.h"
#include <string>
#include <vector>

class FtpSession;

// A whole folder over one data connection, faster than a connection for each
// file. First made for Avalaunch.
class FtpBoost
{
  public:
    FtpBoost(FtpSession &session, FtpServer &server);
    // The client's list has this many lines. Always replies.
    void Upload(int line_count);

  private:
    FtpBoost(const FtpBoost &);
    FtpBoost &operator=(const FtpBoost &);

    bool ReadList(int line_count);
    // False if the connection broke; files that can't be written are only counted
    bool ReceiveEntries(SOCKET data);
    void MakeFolders(const std::string &ftp_path);
    bool ReceiveFile(SOCKET data, const BoostEntry &entry);
    // As much as there is, at most size. 0 if the connection broke.
    size_t ReceiveBlock(SOCKET data, unsigned long long size);

    FtpSession &m_session;
    FtpServer &m_server;
    FtpDataPort m_port;
    std::vector<BoostEntry> m_entries;
    std::string m_folder; // An FTP path
    std::vector<char> m_buffer;
    int m_failed_count;
};

#endif // FTP_BOOST_H_
