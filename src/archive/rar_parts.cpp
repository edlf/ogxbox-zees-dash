#include "rar_parts.h"
#include "text_utils.h"
#include <ctype.h>
#include <stdlib.h>

static const char NUMBERED[] = ".part";
static const size_t EXTENSION_LENGTH = 4; // ".rar"

std::string RarPartName(const std::string &first, size_t index)
{
    if (index == 0 || first.size() < EXTENSION_LENGTH)
    {
        return first;
    }
    const std::string base = first.substr(0, first.size() - EXTENSION_LENGTH);
    size_t digits = base.size();
    while (digits > 0 && isdigit((unsigned char)base[digits - 1]))
    {
        digits--;
    }
    if (digits < base.size() && EndsWithIgnoreCase(base.substr(0, digits), NUMBERED))
    {
        const int width = (int)(base.size() - digits);
        const int number = atoi(base.c_str() + digits) + (int)index;
        return base.substr(0, digits) + FormatText("%0*d", width, number) + first.substr(first.size() - EXTENSION_LENGTH);
    }
    const int number = (int)index - 1;
    const char letter = (char)((isupper((unsigned char)first[first.size() - 1]) ? 'R' : 'r') + number / 100);
    return base + FormatText(".%c%02d", letter, number % 100);
}
