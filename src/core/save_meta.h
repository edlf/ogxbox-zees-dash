#ifndef SAVE_META_H_
#define SAVE_META_H_

// The .xbx text files that name saved games, and how the Xbox counts their
// size. No XDK headers.

#include <string>

const unsigned int SAVE_BLOCK_SIZE = 16 * 1024;

// The first "key=value" line's value, of TitleMeta.xbx, SaveMeta.xbx or
// ContentMeta.xbx. Empty if there is none. Characters outside Latin-1 become
// '?'.
std::string ReadMetaValue(const std::string &data, const std::string &key);

// A folder of saved games: a title ID in hex, but not the Xbox dashboard's own
bool IsTitleFolder(const std::string &name);

unsigned int FileBlocks(unsigned long long size);
// "1 block", "503 blocks", "50,000+ blocks"
std::string DescribeBlocks(unsigned long long blocks);

#endif // SAVE_META_H_
