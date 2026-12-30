#ifndef REMOTE_SERVERS_H_
#define REMOTE_SERVERS_H_

// The FTP servers the dashboard connects to, "servers" in Config.json. No XDK
// headers.

#include "json_document.h"
#include <string>
#include <vector>

const int FTP_PORT = 21;

struct RemoteServer
{
    // As another Xbox usually has it
    RemoteServer();

    std::string name;
    std::string host; // A name or an address
    int port;
    std::string user; // Empty: anonymous
    std::string password;
    bool is_passive;
    std::string remote_folder; // Opened first. Empty: the server's choice
    std::string local_folder;  // In the other pane, empty for none
};

bool operator==(const RemoteServer &a, const RemoteServer &b);

std::vector<RemoteServer> ReadRemoteServers(const JsonValue &document);
void WriteRemoteServers(const std::vector<RemoteServer> &servers, JsonValue &document);

// name, or "name (2)" if a server has it already
std::string FreeServerName(const std::vector<RemoteServer> &servers, const std::string &name);

#endif // REMOTE_SERVERS_H_
