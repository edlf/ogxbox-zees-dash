#ifndef LAUNCH_DATA_H_
#define LAUNCH_DATA_H_

// What a program gets from the one that started it. No XDK headers.

#include <stddef.h>
#include <string>

const size_t LAUNCH_DATA_SIZE = 3072;
const size_t LAUNCH_ARGUMENT_MAX = 299;

// The way emulators and other homebrew programs expect the file to open
std::string MakeLaunchData(const std::string &argument);

#endif // LAUNCH_DATA_H_
