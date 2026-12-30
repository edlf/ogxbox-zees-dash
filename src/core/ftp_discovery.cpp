#include "ftp_discovery.h"
#include "text_utils.h"
#include <algorithm>
#include <vector>

const char DISCOVERY_QUESTION[] = "ping";
static const size_t FIELD_COUNT = 5;

std::string FormatDiscoveryAnswer(const DiscoveredServer &server)
{
    std::string name = server.name;
    std::replace(name.begin(), name.end(), ';', ',');
    return name + ";" + server.user + ";" + server.password + FormatText(";%d;%d", server.port, server.boost ? 1 : 0);
}

bool ParseDiscoveryAnswer(const std::string &answer, DiscoveredServer &server)
{
    std::vector<std::string> fields;
    size_t start = 0;
    size_t end = answer.find(';');
    while (end != std::string::npos)
    {
        fields.push_back(answer.substr(start, end - start));
        start = end + 1;
        end = answer.find(';', start);
    }
    fields.push_back(answer.substr(start));
    if (fields.size() != FIELD_COUNT)
    {
        return false;
    }
    server.name = fields[0];
    server.user = fields[1];
    server.password = fields[2];
    server.port = ParseInt(fields[3], 0, 1, 65535);
    server.boost = fields[4].substr(0, 1) == "1";
    return server.port != 0;
}
