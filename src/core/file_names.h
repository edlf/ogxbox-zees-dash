#ifndef FILE_NAMES_H_
#define FILE_NAMES_H_

// What FAT32 and exFAT drives can store. Their names are Unicode; the
// dashboard's are Latin-1, like FATX's. No XDK headers.

#include <string>
#include <vector>

// Longest file name FAT32 and exFAT hold
const size_t FAT_NAME_MAX = 255;
// The largest file FATX and FAT32 hold
const unsigned long long FAT_FILE_MAX = 0xFFFFFFFF;

bool IsUtf8(const std::string &text);
std::string Latin1ToUtf8(const std::string &text);
// Characters outside Latin-1 become '?', and exact false: the text can't be
// turned back
std::string Utf8ToLatin1(const std::string &text, bool &exact);

// For the names of files: characters outside Latin-1 become their UTF-16 codes,
// "<65E5672C>.txt". No file has a < in its name, so it can be turned back.
std::string NameFromUtf8(const std::string &utf8);
std::string NameFromUtf16(const std::vector<unsigned int> &codes);
std::string NameToUtf8(const std::string &name);

bool IsValidFatName(const std::string &name);

#endif // FILE_NAMES_H_
