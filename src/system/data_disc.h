#ifndef DATA_DISC_H_
#define DATA_DISC_H_

// Discs written with a PC. The Xbox's kernel only reads game and video discs, so
// files.h and FileStream choose these functions for the others. They can be used
// from any thread; those that return false leave GetLastError()'s code.

#include "files.h"
#include <string>
#include <vector>

// Looks at a new disc the first time it's asked
bool IsOnDataDisc(const std::string &path);
// The disc was changed or taken out
void ForgetDataDisc();

// In any order
bool ListDataDiscFolder(const std::string &folder, std::vector<FileEntry> &entries);
bool FindDataDiscItem(const std::string &path, FileEntry &entry);

// An open file
struct DataDiscFile;
// NULL if it failed
DataDiscFile *OpenDataDiscFile(const std::string &path);
bool ReadDataDiscFile(DataDiscFile *file, void *data, DWORD size, DWORD &read);
void SeekDataDiscFile(DataDiscFile *file, unsigned long long offset);
unsigned long long DataDiscFileSize(const DataDiscFile *file);
void CloseDataDiscFile(DataDiscFile *file);

#endif // DATA_DISC_H_
