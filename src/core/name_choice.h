#ifndef NAME_CHOICE_H_
#define NAME_CHOICE_H_

#include <string>

// The index of name in names, whatever its case. 0, their default, if it isn't one of them.
int FindName(const char *const *names, int count, const std::string &name);

#endif // NAME_CHOICE_H_
