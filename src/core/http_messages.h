#ifndef HTTP_MESSAGES_H_
#define HTTP_MESSAGES_H_

// Addresses and headers of HTTP. No XDK headers.

#include <string>

struct HttpUrl
{
    std::string host;
    int port;
    std::string path; // With the query, starts with a slash
};

// "http://host:port/path", also without "http://". False for others, such as https.
bool ParseHttpUrl(const std::string &text, HttpUrl &url);
std::string FormatHttpUrl(const HttpUrl &url);
// Where a redirection from url leads; it can leave out the host
std::string ResolveHttpUrl(const HttpUrl &url, const std::string &location);

struct HttpHeader
{
    int status; // 0 if it isn't one
    std::string location;
    bool has_size;
    unsigned long long size;
};
// Up to the empty line
HttpHeader ParseHttpHeader(const std::string &text);

#endif // HTTP_MESSAGES_H_
