#ifndef XBE_FILE_H_
#define XBE_FILE_H_

#include "drives.h"
#include "xbe_header.h"
#include <string>
#include <vector>

bool ReadXbeInfo(const std::string &path, XbeInfo &info);
// The title image's bytes, empty if it has none
std::vector<unsigned char> ReadXbeTitleImage(const std::string &path);

// Starts the xbe with D: on its folder. It gets the argument if there is one.
// Returns only if that failed.
void LaunchXbe(const Drives &drives, const std::string &path, const std::string &argument);
// Whatever the console starts without a disc. Doesn't return.
void LaunchDefaultDashboard();

#endif // XBE_FILE_H_
