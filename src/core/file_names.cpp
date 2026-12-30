#include "file_names.h"
#include <stdlib.h>
#include <string.h>

std::string Latin1ToUtf8(const std::string &text)
{
    std::string utf8;
    for (size_t i = 0; i < text.size(); i++)
    {
        const unsigned char c = (unsigned char)text[i];
        if (c < 0x80)
        {
            utf8 += (char)c;
        }
        else
        {
            utf8 += (char)(0xC0 | (c >> 6));
            utf8 += (char)(0x80 | (c & 0x3F));
        }
    }
    return utf8;
}

static bool is_continuation(char c)
{
    return ((unsigned char)c & 0xC0) == 0x80;
}

static const unsigned int NOT_A_CHARACTER = 0xFFFFFFFF;
static const unsigned int FIRST_SURROGATE = 0xD800;
static const unsigned int FIRST_LOW_SURROGATE = 0xDC00;
static const unsigned int LAST_SURROGATE = 0xDFFF;
static const unsigned int FIRST_IN_TWO_CODES = 0x10000;
static const unsigned int LAST_CHARACTER = 0x10FFFF;

// The bytes that follow the first one of a character, -1 if it can't be the first
static int count_following(unsigned char first)
{
    return (first < 0x80) ? 0 : ((first & 0xE0) == 0xC0) ? 1 : ((first & 0xF0) == 0xE0) ? 2 : ((first & 0xF8) == 0xF0) ? 3 : -1;
}

// The character at i, which moves behind it
static unsigned int read_character(const std::string &utf8, size_t &i)
{
    static const unsigned int smallest[] = {0, 0x80, 0x800, FIRST_IN_TWO_CODES};
    const unsigned char first = (unsigned char)utf8[i++];
    const int following = count_following(first);
    unsigned int code = (following <= 0) ? first : first & (0x3F >> following);
    int found = 0;
    while (found < following && i < utf8.size() && is_continuation(utf8[i]))
    {
        code = (code << 6) | ((unsigned char)utf8[i++] & 0x3F);
        found++;
    }
    const bool is_surrogate = code >= FIRST_SURROGATE && code <= LAST_SURROGATE;
    if (found == following && code >= smallest[following] && code <= LAST_CHARACTER && !is_surrogate)
    {
        return code;
    }
    while (i < utf8.size() && is_continuation(utf8[i]))
    {
        i++;
    }
    return NOT_A_CHARACTER;
}

bool IsUtf8(const std::string &text)
{
    size_t i = 0;
    while (i < text.size())
    {
        if (read_character(text, i) == NOT_A_CHARACTER)
        {
            return false;
        }
    }
    return true;
}

std::string Utf8ToLatin1(const std::string &text, bool &exact)
{
    std::string latin;
    exact = true;
    size_t i = 0;
    while (i < text.size())
    {
        const unsigned int character = read_character(text, i);
        const bool is_latin = character < 0x100;
        latin += is_latin ? (char)character : '?';
        exact = exact && is_latin;
    }
    return latin;
}

static std::string hex_code(unsigned int code)
{
    static const char digits[] = "0123456789ABCDEF";
    std::string hex;
    for (int shift = 12; shift >= 0; shift -= 4)
    {
        hex += digits[(code >> shift) & 15];
    }
    return hex;
}

static std::string to_codes(unsigned int character)
{
    if (character < FIRST_IN_TWO_CODES)
    {
        return hex_code(character);
    }
    const unsigned int rest = character - FIRST_IN_TWO_CODES;
    return hex_code(FIRST_SURROGATE + (rest >> 10)) + hex_code(FIRST_LOW_SURROGATE + (rest & 0x3FF));
}

std::string NameFromUtf8(const std::string &utf8)
{
    std::string name;
    bool in_codes = false;
    size_t i = 0;
    while (i < utf8.size())
    {
        const unsigned int character = read_character(utf8, i);
        const bool needs_codes = character >= 0x100 && character != NOT_A_CHARACTER;
        if (needs_codes != in_codes)
        {
            name += needs_codes ? '<' : '>';
            in_codes = needs_codes;
        }
        name += needs_codes ? to_codes(character) : std::string(1, character < 0x100 ? (char)character : '?');
    }
    return name + (in_codes ? ">" : "");
}

// The codes from the < at start to its >, none if it's something else
static std::vector<unsigned int> read_codes(const std::string &name, size_t start)
{
    std::vector<unsigned int> codes;
    const size_t end = name.find('>', start);
    if (end == std::string::npos || (end - start - 1) % 4 != 0)
    {
        return codes;
    }
    for (size_t i = start + 1; i < end; i += 4)
    {
        const std::string digits = name.substr(i, 4);
        const unsigned int code = strtoul(digits.c_str(), NULL, 16);
        if (digits.find_first_not_of("0123456789ABCDEFabcdef") != std::string::npos || code < 0x100)
        {
            return std::vector<unsigned int>();
        }
        codes.push_back(code);
    }
    return codes;
}

static std::string to_utf8(unsigned int character)
{
    if (character < 0x80)
    {
        return std::string(1, (char)character);
    }
    std::string utf8;
    const int following = (character < 0x800) ? 1 : (character < FIRST_IN_TWO_CODES) ? 2 : 3;
    utf8 += (char)((0xFF00 >> (following + 1)) | (character >> (6 * following)));
    for (int i = following - 1; i >= 0; i--)
    {
        utf8 += (char)(0x80 | ((character >> (6 * i)) & 0x3F));
    }
    return utf8;
}

static std::string codes_to_utf8(const std::vector<unsigned int> &codes)
{
    std::string utf8;
    for (size_t i = 0; i < codes.size(); i++)
    {
        const bool is_first_half = codes[i] >= FIRST_SURROGATE && codes[i] < FIRST_LOW_SURROGATE && i + 1 < codes.size() &&
                                   codes[i + 1] >= FIRST_LOW_SURROGATE && codes[i + 1] <= LAST_SURROGATE;
        const unsigned int character =
            is_first_half ? FIRST_IN_TWO_CODES + ((codes[i] - FIRST_SURROGATE) << 10) + (codes[i + 1] - FIRST_LOW_SURROGATE) : codes[i];
        utf8 += to_utf8(character);
        i += is_first_half ? 1 : 0;
    }
    return utf8;
}

std::string NameFromUtf16(const std::vector<unsigned int> &codes)
{
    return NameFromUtf8(codes_to_utf8(codes));
}

std::string NameToUtf8(const std::string &name)
{
    std::string utf8;
    for (size_t i = 0; i < name.size(); i++)
    {
        const std::vector<unsigned int> codes = (name[i] == '<') ? read_codes(name, i) : std::vector<unsigned int>();
        utf8 += codes.empty() ? Latin1ToUtf8(name.substr(i, 1)) : codes_to_utf8(codes);
        i += codes.empty() ? 0 : codes.size() * 4 + 1;
    }
    return utf8;
}

// In UTF-16, like the drives count
static size_t length_of(const std::string &utf8)
{
    size_t length = 0;
    for (size_t i = 0; i < utf8.size(); i++)
    {
        const unsigned char c = (unsigned char)utf8[i];
        length += is_continuation(utf8[i]) ? 0 : (c >= 0xF0) ? 2 : 1;
    }
    return length;
}

// Dots and spaces at the end would be dropped
bool IsValidFatName(const std::string &name)
{
    const std::string utf8 = NameToUtf8(name);
    if (utf8.empty() || length_of(utf8) > FAT_NAME_MAX || utf8[utf8.size() - 1] == '.' || utf8[utf8.size() - 1] == ' ')
    {
        return false;
    }
    for (size_t i = 0; i < utf8.size(); i++)
    {
        if ((unsigned char)utf8[i] < 0x20 || utf8[i] == 0x7F || strchr("\"*/:<>?\\|", utf8[i]) != NULL)
        {
            return false;
        }
    }
    return true;
}
