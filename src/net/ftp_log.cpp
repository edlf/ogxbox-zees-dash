#include "ftp_log.h"

static const size_t LINES_MAX = 1000;

void FtpLog::Add(FtpLogKind kind, const std::string &text)
{
    size_t start = 0;
    while (start <= text.size())
    {
        size_t end = text.find('\n', start);
        end = (end == std::string::npos) ? text.size() : end;
        const FtpLogLine line = {kind, text.substr(start, end - start)};
        m_lines.push_back(line);
        start = end + 1;
    }
    while (m_lines.size() > LINES_MAX)
    {
        m_lines.pop_front();
    }
}

std::string FtpLog::Text() const
{
    std::string text;
    for (size_t i = 0; i < m_lines.size(); i++)
    {
        text += (m_lines[i].kind == FTP_LOG_COMMAND ? "> " : "  ") + m_lines[i].text + "\r\n";
    }
    return text;
}
