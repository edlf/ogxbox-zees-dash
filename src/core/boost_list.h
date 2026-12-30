#ifndef BOOST_LIST_H_
#define BOOST_LIST_H_

// What a client sends before a "boost" upload: the folders and files whose
// contents follow over one connection. No XDK headers.

#include <string>

struct BoostEntry
{
    bool is_folder;
    std::string name; // A folder's path, or the name of a file in the last folder
    unsigned long long size;
};

// "D,/E/Games/Halo", "F,default.xbe,1234"; false if it isn't one
bool ParseBoostLine(const std::string &line, BoostEntry &entry);
std::string FormatBoostLine(const BoostEntry &entry);
// The port in the answer to the list, "- <entries> <port>"; 0 if there is none
int ParseBoostPort(const std::string &reply);
// The FTP path of a folder the client names as "/E/Games", "E:\Games", or from current
std::string ResolveBoostFolder(const std::string &current, const std::string &folder);

#endif // BOOST_LIST_H_
