#ifndef FATX_NAMES_H_
#define FATX_NAMES_H_

// Names from elsewhere, like FTP clients, made into ones the hard disk can store.
// The same name always becomes the same one. No XDK headers.

#include <string>
#include <vector>

// In UTF-8 or Latin-1. Valid ones stay as they are.
std::string MakeFatxName(const std::string &name);
// Each folder and the file of "E:\Games\..."
std::string MakeFatxPath(const std::string &path);
// For all names of a folder: two that would become the same stay different, also
// if only their case is
std::vector<std::string> MakeFatxNames(const std::vector<std::string> &names);
// For whole trees, "folder\file" without a drive. Names that only differ in case
// stay: archives write one folder's in several ways.
std::vector<std::string> MakeFatxPaths(const std::vector<std::string> &paths);

#endif // FATX_NAMES_H_
