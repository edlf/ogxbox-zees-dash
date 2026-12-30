#include "http_messages.h"
#include "ftp_protocol.h"
#include "text_utils.h"

static const char SCHEME[] = "http://";
static const size_t SCHEME_LENGTH = sizeof(SCHEME) - 1;
static const int HTTP_PORT = 80;

// Addresses can have others in their query
static bool has_any_scheme(const std::string &address)
{
    const size_t mark = address.find("://");
    return mark != std::string::npos && mark < address.find_first_of("/?#");
}

bool ParseHttpUrl(const std::string &text, HttpUrl &url)
{
    const std::string trimmed = Trim(text);
    const bool has_scheme = EqualsIgnoreCase(trimmed.substr(0, SCHEME_LENGTH), SCHEME);
    const std::string address = has_scheme ? trimmed.substr(SCHEME_LENGTH) : trimmed;
    const size_t host_end = address.find_first_of("/?#");
    const std::string host = address.substr(0, host_end);
    const std::string path = (host_end == std::string::npos) ? "" : address.substr(host_end, address.find('#') - host_end);
    const size_t colon = host.find(':');
    url.host = host.substr(0, colon);
    url.port = (colon == std::string::npos) ? HTTP_PORT : ParseInt(host.substr(colon + 1), 0, 1, 65535);
    url.path = (path.empty() || path[0] != '/') ? "/" + path : path;
    const bool has_other_scheme = !has_scheme && has_any_scheme(trimmed);
    return !has_other_scheme && !url.host.empty() && url.port != 0 && trimmed.find_first_of(" \r\n\t") == std::string::npos;
}

std::string FormatHttpUrl(const HttpUrl &url)
{
    return SCHEME + url.host + (url.port == HTTP_PORT ? "" : FormatText(":%d", url.port)) + url.path;
}

std::string ResolveHttpUrl(const HttpUrl &url, const std::string &location)
{
    if (has_any_scheme(location))
    {
        return location;
    }
    if (location.compare(0, 2, "//") == 0)
    {
        return "http:" + location;
    }
    HttpUrl target = url;
    const std::string folder = url.path.substr(0, url.path.rfind('/', url.path.find('?')) + 1);
    target.path = (location.compare(0, 1, "/") == 0) ? location : folder + location;
    return FormatHttpUrl(target);
}

static void read_field(const std::string &line, HttpHeader &header)
{
    const size_t colon = line.find(':');
    if (colon == std::string::npos)
    {
        return;
    }
    const std::string name = Trim(line.substr(0, colon));
    const std::string value = Trim(line.substr(colon + 1));
    if (EqualsIgnoreCase(name, "Location"))
    {
        header.location = value;
    }
    else if (EqualsIgnoreCase(name, "Content-Length"))
    {
        header.has_size = ParseFtpOffset(value, header.size);
    }
}

HttpHeader ParseHttpHeader(const std::string &text)
{
    HttpHeader header;
    header.has_size = false;
    header.size = 0;
    // "HTTP/1.1 200 OK"
    const size_t space = text.find(' ');
    const bool is_http = text.compare(0, 5, "HTTP/") == 0 && space != std::string::npos;
    header.status = is_http ? ParseInt(text.substr(space + 1, 3), 0, 100, 999) : 0;
    size_t start = text.find('\n');
    while (start != std::string::npos)
    {
        const size_t end = text.find('\n', start + 1);
        read_field(text.substr(start + 1, end - start - 1), header);
        start = end;
    }
    return header;
}
