#include "remote_servers.h"
#include "config_text.h"
#include "path_utils.h"
#include "text_utils.h"

RemoteServer::RemoteServer() : port(FTP_PORT), user("xbox"), password("xbox"), is_passive(true)
{
}

bool operator==(const RemoteServer &a, const RemoteServer &b)
{
    return a.name == b.name && a.host == b.host && a.port == b.port && a.user == b.user && a.password == b.password && a.is_passive == b.is_passive &&
           a.remote_folder == b.remote_folder && a.local_folder == b.local_folder;
}

std::vector<RemoteServer> ReadRemoteServers(const JsonValue &document)
{
    std::vector<RemoteServer> servers;
    const std::vector<JsonValue> &written = document.Get("servers").Values();
    for (size_t i = 0; i < written.size(); i++)
    {
        RemoteServer server;
        server.host = Trim(ReadConfigText(written[i], "host"));
        server.name = ReadConfigText(written[i], "name", server.host);
        server.port = written[i].Get("port").AsInt(FTP_PORT, 1, 65535);
        server.user = ReadConfigText(written[i], "user");
        server.password = ReadConfigText(written[i], "password");
        server.is_passive = written[i].Get("passive").AsBool(true);
        server.remote_folder = ReadConfigText(written[i], "remoteFolder");
        const std::string folder = ReadConfigText(written[i], "localFolder");
        server.local_folder = folder.empty() ? "" : NormalizePath(folder);
        if (!server.host.empty())
        {
            servers.push_back(server);
        }
    }
    return servers;
}

void WriteRemoteServers(const std::vector<RemoteServer> &servers, JsonValue &document)
{
    JsonValue written = JsonValue::Array();
    for (size_t i = 0; i < servers.size(); i++)
    {
        const RemoteServer &server = servers[i];
        JsonValue item = JsonValue::Object();
        item.Set("name", MakeConfigText(server.name));
        item.Set("host", MakeConfigText(server.host));
        item.Set("port", JsonValue::Number(server.port));
        item.Set("user", MakeConfigText(server.user));
        item.Set("password", MakeConfigText(server.password));
        item.Set("passive", JsonValue::Bool(server.is_passive));
        item.Set("remoteFolder", MakeConfigText(server.remote_folder));
        item.Set("localFolder", MakeConfigText(server.local_folder.empty() ? "" : ConfigPath(server.local_folder)));
        written.Add(item);
    }
    document.Set("servers", written);
}

static bool is_taken(const std::vector<RemoteServer> &servers, const std::string &name)
{
    bool taken = false;
    for (size_t i = 0; i < servers.size(); i++)
    {
        taken = taken || EqualsIgnoreCase(servers[i].name, name);
    }
    return taken;
}

std::string FreeServerName(const std::vector<RemoteServer> &servers, const std::string &name)
{
    std::string free_name = name;
    for (int number = 2; is_taken(servers, free_name); number++)
    {
        free_name = name + FormatText(" (%d)", number);
    }
    return free_name;
}
