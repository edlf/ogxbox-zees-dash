#ifndef FTP_LOG_H_
#define FTP_LOG_H_

#include <deque>
#include <string>

enum FtpLogKind
{
    FTP_LOG_NOTE, // The dashboard's own
    FTP_LOG_COMMAND,
    FTP_LOG_REPLY,
    FTP_LOG_PROBLEM
};

struct FtpLogLine
{
    FtpLogKind kind;
    std::string text;
};

// What was said to FTP servers, without passwords. The tasks write it while they
// run, so it's only read when none does.
class FtpLog
{
  public:
    // A line for each in text. The oldest go when there are many.
    void Add(FtpLogKind kind, const std::string &text);
    void Clear()
    {
        m_lines.clear();
    }
    const std::deque<FtpLogLine> &Lines() const
    {
        return m_lines;
    }
    std::string Text() const;

  private:
    std::deque<FtpLogLine> m_lines;
};

#endif // FTP_LOG_H_
