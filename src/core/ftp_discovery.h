#ifndef FTP_DISCOVERY_H_
#define FTP_DISCOVERY_H_

// How dashboards find each other's FTP servers: one asks everybody on the
// network, the others answer "name;user;password;port;boost". No XDK headers.

#include <string>

const unsigned short DISCOVERY_PORT = 4905;
extern const char DISCOVERY_QUESTION[]; // "ping"

struct DiscoveredServer
{
    std::string name; // The console's
    std::string user;
    std::string password;
    int port;
    bool boost; // Takes whole folders at once
};

std::string FormatDiscoveryAnswer(const DiscoveredServer &server);
// False if it isn't one
bool ParseDiscoveryAnswer(const std::string &answer, DiscoveredServer &server);

#endif // FTP_DISCOVERY_H_
