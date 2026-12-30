#include "ftp_protocol.h"
#include "text_utils.h"

FtpCommand ParseFtpCommand(const std::string &line)
{
    FtpCommand command;
    const size_t space = line.find(' ');
    command.verb = line.substr(0, space);
    for (size_t i = 0; i < command.verb.size(); i++)
    {
        const char c = command.verb[i];
        command.verb[i] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
    }
    if (space != std::string::npos)
    {
        command.argument = line.substr(space + 1);
    }
    return command;
}

bool ParseFtpAddress(const std::string &argument, FtpAddress &address)
{
    int numbers[6];
    size_t start = 0;
    for (int i = 0; i < 6; i++)
    {
        const size_t comma = argument.find(',', start);
        if ((comma == std::string::npos) != (i == 5))
        {
            return false;
        }
        numbers[i] = ParseInt(argument.substr(start, comma - start), -1, 0, 255);
        if (numbers[i] < 0)
        {
            return false;
        }
        start = comma + 1;
    }
    for (int i = 0; i < 4; i++)
    {
        address.ip[i] = (unsigned char)numbers[i];
    }
    address.port = (unsigned short)(numbers[4] * 256 + numbers[5]);
    return address.port != 0;
}

std::string FormatFtpAddress(const FtpAddress &address)
{
    return FormatText("%d,%d,%d,%d,%d,%d", address.ip[0], address.ip[1], address.ip[2], address.ip[3], address.port / 256, address.port % 256);
}

bool SplitQuotedPath(const std::string &argument, std::string &path, std::string &rest)
{
    const size_t end = argument.find('"', 1);
    if (argument.empty() || argument[0] != '"' || end == std::string::npos)
    {
        return false;
    }
    path = argument.substr(1, end - 1);
    rest = Trim(argument.substr(end + 1));
    return true;
}

bool ParseFtpOffset(const std::string &argument, unsigned long long &offset)
{
    const std::string digits = Trim(argument);
    if (digits.empty() || digits.size() > 18)
    {
        return false;
    }
    unsigned long long number = 0;
    for (size_t i = 0; i < digits.size(); i++)
    {
        if (digits[i] < '0' || digits[i] > '9')
        {
            return false;
        }
        number = number * 10 + (digits[i] - '0');
    }
    offset = number;
    return true;
}

std::string QuoteFtpPath(const std::string &path)
{
    std::string quoted = "\"";
    for (size_t i = 0; i < path.size(); i++)
    {
        quoted += path[i];
        if (path[i] == '"')
        {
            quoted += '"';
        }
    }
    return quoted + "\"";
}

std::string FormatFtpListLine(const FtpListEntry &entry, int current_year)
{
    static const char *const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const char *month = (entry.month >= 1 && entry.month <= 12) ? months[entry.month - 1] : months[0];
    const std::string when = (entry.year == current_year) ? FormatText("%s %2d %02d:%02d", month, entry.day, entry.hour, entry.minute)
                                                          : FormatText("%s %2d  %4d", month, entry.day, entry.year);

    // The runtimes' 64 bit formats differ, so the size is written here
    std::string size;
    unsigned long long rest = entry.size;
    do
    {
        size.insert(size.begin(), (char)('0' + (int)(rest % 10)));
        rest /= 10;
    } while (rest != 0);

    return std::string(entry.is_folder ? "drwxrwxrwx" : "-rwxrwxrwx") + " 1 xbox xbox " + size + " " + when + " " + entry.name + "\r\n";
}
