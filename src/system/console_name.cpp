#include "console_name.h"
#include "text_utils.h"
#include <xtl.h>

static const char DEFAULT_NAME[] = "Xbox";

// The newest of the console's nicknames, which games offer too
std::string ReadConsoleName()
{
    WCHAR nickname[MAX_NICKNAME];
    HANDLE names = XFindFirstNickname(FALSE, nickname, MAX_NICKNAME);
    if (names == INVALID_HANDLE_VALUE)
    {
        return DEFAULT_NAME;
    }
    XFindClose(names);
    std::string name;
    for (int i = 0; i < MAX_NICKNAME && nickname[i] != 0; i++)
    {
        name += (nickname[i] < 0x100) ? (char)nickname[i] : '?';
    }
    return name;
}

bool SaveConsoleName(const std::string &name)
{
    return XSetNickname(Widen(name.substr(0, CONSOLE_NAME_MAX)).c_str(), TRUE) != FALSE;
}
