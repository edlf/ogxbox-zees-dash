#ifndef FTP_REPLIES_H_
#define FTP_REPLIES_H_

// What other FTP servers answer. No XDK headers.

#include "ftp_protocol.h"
#include <string>
#include <vector>

struct FtpReply
{
    FtpReply() : code(0)
    {
    }
    bool IsGood() const
    {
        return code >= 200 && code < 300;
    }
    int code;         // 0 if it isn't one
    std::string text; // Without the codes, with a line for each
};

// Puts a reply together from its lines: "211-Features:", " SIZE", "211 End"
class FtpReplyReader
{
  public:
    FtpReplyReader() : m_complete(false)
    {
    }
    // True once it's complete
    bool Add(const std::string &line);
    const FtpReply &Reply() const
    {
        return m_reply;
    }

  private:
    FtpReply m_reply;
    bool m_complete;
};

// PASV's "Entering Passive Mode (192,168,0,2,4,1)"
bool ParsePassiveReply(const std::string &text, FtpAddress &address);
// PWD's "/E/Games" is the current directory; empty if there is none
std::string ParseFolderReply(const std::string &text);

struct FtpListDate
{
    int year;
    int month; // From 1
};
// A line like Unix's "ls -l" or Windows' "dir" writes. today is for lines without
// a year. False for others, and for "." and "..".
bool ParseFtpListLine(const std::string &line, const FtpListDate &today, FtpListEntry &entry);

// "/E/Games" and "Halo". Names keep what other systems allow in them.
std::string JoinFtpPath(const std::string &folder, const std::string &name);
// "/" is in itself
std::string ParentFtpPath(const std::string &path);
std::string FtpFileName(const std::string &path);

#endif // FTP_REPLIES_H_
