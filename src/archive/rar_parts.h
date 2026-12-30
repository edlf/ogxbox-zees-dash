#ifndef RAR_PARTS_H_
#define RAR_PARTS_H_

#include <stddef.h>
#include <string>

// The name of a part of a rar, from its first one's (0). "Game.part1.rar" goes on
// with "Game.part2.rar", "Game.rar" with "Game.r00".
std::string RarPartName(const std::string &first, size_t index);

#endif // RAR_PARTS_H_
