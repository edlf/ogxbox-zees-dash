#include "boost_list.h"
#include "ftp_protocol.h"
#include "path_utils.h"
#include "text_utils.h"

bool ParseBoostLine(const std::string &line, BoostEntry &entry)
{
    entry.is_folder = line.compare(0, 2, "D,") == 0;
    entry.name = (line.size() > 2) ? line.substr(2) : "";
    entry.size = 0;
    if (entry.is_folder)
    {
        return !entry.name.empty();
    }
    // Names may have commas too
    const size_t comma = entry.name.rfind(',');
    if (line.compare(0, 2, "F,") != 0 || comma == std::string::npos || comma == 0 || !ParseFtpOffset(entry.name.substr(comma + 1), entry.size))
    {
        return false;
    }
    entry.name.erase(comma);
    return true;
}

std::string FormatBoostLine(const BoostEntry &entry)
{
    return entry.is_folder ? "D," + entry.name : "F," + entry.name + FormatText(",%I64u", entry.size);
}

int ParseBoostPort(const std::string &reply)
{
    const size_t space = reply.rfind(' ');
    return (reply.compare(0, 2, "- ") == 0 && space > 1) ? ParseInt(reply.substr(space + 1), 0, 1, 65535) : 0;
}

std::string ResolveBoostFolder(const std::string &current, const std::string &folder)
{
    const bool has_drive = folder.find(':') != std::string::npos;
    return ResolveFtpPath(has_drive ? "/" : current, folder);
}
