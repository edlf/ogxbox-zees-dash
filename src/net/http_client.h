#ifndef HTTP_CLIENT_H_
#define HTTP_CLIENT_H_

#include "connection.h"
#include "http_messages.h"
#include <string>

// Gets what a server sends
class HttpReceiver
{
  public:
    virtual ~HttpReceiver()
    {
    }
    // size is 0 if the server didn't tell. Before the data.
    virtual void OnSize(unsigned long long size) = 0;
    // False to stop
    virtual bool OnData(const char *data, int size) = 0;
};

// Fetches files from web servers, for work on a thread of its own. There is no
// https. What fails leaves why in Problem(), empty if it was stopped.
class HttpClient
{
  public:
    HttpClient();

    // Follows redirections
    bool Fetch(const std::string &address, HttpReceiver &receiver, const StopCheck &stop);
    const std::string &Problem() const
    {
        return m_problem;
    }

  private:
    HttpClient(const HttpClient &);
    HttpClient &operator=(const HttpClient &);

    // Up to the header, which is then in m_header
    bool Ask(const HttpUrl &url, const StopCheck &stop);
    bool ReceiveHeader(const StopCheck &stop);
    bool ReceiveBody(HttpReceiver &receiver, const StopCheck &stop);
    // Always false
    bool Fail(const std::string &problem);

    Connection m_connection;
    HttpHeader m_header;
    std::string m_received; // After the header
    std::string m_problem;
};

#endif // HTTP_CLIENT_H_
