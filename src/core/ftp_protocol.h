#ifndef FTP_PROTOCOL_H_
#define FTP_PROTOCOL_H_

// The parts of the FTP server that are only text. No XDK headers.

#include <string>

struct FtpCommand
{
    std::string verb; // Upper case
    std::string argument;
};

FtpCommand ParseFtpCommand(const std::string &line);

struct FtpAddress
{
    unsigned char ip[4];
    unsigned short port;
};

// PORT's "192,168,0,2,4,1"
bool ParseFtpAddress(const std::string &argument, FtpAddress &address);
std::string FormatFtpAddress(const FtpAddress &address);
// SITE XBERENAME's "path with spaces" new name; false without the quotes
bool SplitQuotedPath(const std::string &argument, std::string &path, std::string &rest);
// REST's offset; false if it isn't a number
bool ParseFtpOffset(const std::string &argument, unsigned long long &offset);
// "257" replies double the quotes in the path
std::string QuoteFtpPath(const std::string &path);

struct FtpListEntry
{
    std::string name;
    bool is_folder;
    unsigned long long size;
    int year;
    int month; // From 1
    int day;
    int hour;
    int minute;
    bool is_link; // To a file or a folder that is somewhere else
};

// One "ls -l" line, with the line end. current_year decides between the time and the year.
std::string FormatFtpListLine(const FtpListEntry &entry, int current_year);

#endif // FTP_PROTOCOL_H_
