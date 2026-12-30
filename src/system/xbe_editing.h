#ifndef XBE_EDITING_H_
#define XBE_EDITING_H_

#include <string>

// Changes the name the xbe has in menus. False leaves GetLastError()'s code.
bool WriteXbeTitle(const std::string &path, const std::string &title);

#endif // XBE_EDITING_H_
