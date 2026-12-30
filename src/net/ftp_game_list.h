#ifndef FTP_GAME_LIST_H_
#define FTP_GAME_LIST_H_

#include "archive_jobs.h"
#include "ftp_server.h"
#include "xbe_header.h"

class FtpSession;

// What PC programs that manage games ask for
class FtpGameList
{
  public:
    FtpGameList(FtpSession &session, FtpServer &server) : m_session(session), m_server(server)
    {
    }
    // A line for every game in the folder, and their pictures in a zip. Always replies.
    void SendGames(const std::string &folder);
    // Replies whether there is a zip
    void TellPictures();
    // Lists everything in the folder in a text file. Always replies.
    void WriteTree(const std::string &folder);

  private:
    FtpGameList(const FtpGameList &);
    FtpGameList &operator=(const FtpGameList &);

    // Where the files go, on the first cache drive with room; empty if none has any
    std::string OutputPath(const char *name) const;
    bool SendGame(const std::string &folder);
    void WritePictures(const std::vector<std::string> &games) const;
    bool AddPicture(ZipWriter &zip, const std::string &folder) const;
    void AddTree(const std::string &folder, std::string &text) const;

    FtpSession &m_session;
    FtpServer &m_server;
};

#endif // FTP_GAME_LIST_H_
