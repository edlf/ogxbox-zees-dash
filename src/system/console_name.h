#ifndef CONSOLE_NAME_H_
#define CONSOLE_NAME_H_

// The name other consoles and games see

#include <string>

const size_t CONSOLE_NAME_MAX = 31;

// "Xbox" if it has none
std::string ReadConsoleName();
bool SaveConsoleName(const std::string &name);

#endif // CONSOLE_NAME_H_
