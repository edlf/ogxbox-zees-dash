#include "http_client.h"
#include "text_utils.h"
#include "translation.h"
#include <vector>

static const int REDIRECTIONS_MAX = 5;
static const int STATUS_GOOD = 200;
static const size_t HEADER_MAX = 16 * 1024;
static const size_t BUFFER_SIZE = 64 * 1024;

HttpClient::HttpClient() : m_header(ParseHttpHeader(""))
{
}

bool HttpClient::Fail(const std::string &problem)
{
    m_problem = problem;
    m_connection.Close();
    return false;
}

static bool is_redirection(int status)
{
    return status == 301 || status == 302 || status == 303 || status == 307 || status == 308;
}

bool HttpClient::Fetch(const std::string &address, HttpReceiver &receiver, const StopCheck &stop)
{
    std::string target = address;
    for (int i = 0; i <= REDIRECTIONS_MAX; i++)
    {
        HttpUrl url;
        if (!ParseHttpUrl(target, url))
        {
            return Fail(Say("%1 can't be opened. Only http:// works.", target));
        }
        if (!Ask(url, stop))
        {
            return false;
        }
        if (!is_redirection(m_header.status))
        {
            return m_header.status == STATUS_GOOD ? ReceiveBody(receiver, stop)
                                                  : Fail(Say("%1 doesn't have it (error %2).", url.host, FormatText("%d", m_header.status)));
        }
        target = ResolveHttpUrl(url, m_header.location);
    }
    return Fail(Translated("The server sends one from place to place."));
}

// 1.0, so the answer comes in one piece
bool HttpClient::Ask(const HttpUrl &url, const StopCheck &stop)
{
    if (!m_connection.Open(url.host, url.port, stop))
    {
        return Fail(m_connection.Problem());
    }
    const std::string host = (url.port == 80) ? url.host : url.host + FormatText(":%d", url.port);
    const std::string request =
        "GET " + url.path + " HTTP/1.0\r\nHost: " + host + "\r\nUser-Agent: Mozilla/4.0 (compatible; Xbox)\r\nAccept: */*\r\nConnection: close\r\n\r\n";
    if (!m_connection.Send(request.data(), (int)request.size(), stop))
    {
        return Fail(m_connection.Problem());
    }
    return ReceiveHeader(stop);
}

bool HttpClient::ReceiveHeader(const StopCheck &stop)
{
    static const char HEADER_END[] = "\r\n\r\n";
    m_received.erase();
    size_t end = std::string::npos;
    while (end == std::string::npos)
    {
        char data[1024];
        const int size = m_connection.Receive(data, sizeof(data), stop);
        if (size <= 0 || m_received.size() > HEADER_MAX)
        {
            return Fail(size < 0 ? m_connection.Problem() : Translated("This isn't a web server."));
        }
        m_received.append(data, size);
        end = m_received.find(HEADER_END);
    }
    m_header = ParseHttpHeader(m_received.substr(0, end));
    m_received.erase(0, end + sizeof(HEADER_END) - 1);
    return m_header.status != 0 || Fail(Translated("This isn't a web server."));
}

bool HttpClient::ReceiveBody(HttpReceiver &receiver, const StopCheck &stop)
{
    std::vector<char> buffer(BUFFER_SIZE);
    receiver.OnSize(m_header.size);
    unsigned long long done = m_received.size();
    bool is_wanted = m_received.empty() || receiver.OnData(m_received.data(), (int)m_received.size());
    int size = 1;
    while (is_wanted && size > 0 && (!m_header.has_size || done < m_header.size))
    {
        size = m_connection.Receive(&buffer[0], (int)buffer.size(), stop);
        done += (size > 0) ? size : 0;
        is_wanted = size <= 0 || receiver.OnData(&buffer[0], size);
    }
    if (size < 0)
    {
        return Fail(m_connection.Problem());
    }
    if (!is_wanted || (m_header.has_size && done < m_header.size))
    {
        return Fail(is_wanted ? Translated("The connection broke.") : Translated("It's too large."));
    }
    m_connection.Close();
    return true;
}
