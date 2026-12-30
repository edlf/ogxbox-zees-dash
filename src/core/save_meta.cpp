#include "save_meta.h"
#include "text_utils.h"
#include "translation.h"

// A signed ContentMeta.xbx has a header, with the offset of its text here
static const size_t SIGNED_TEXT_OFFSET = 0x34;
static const char DASHBOARD_FOLDER[] = "fffe0000";
static const unsigned long long BLOCKS_SHOWN_MAX = 50000;

static bool has_utf16_mark(const std::string &data, size_t offset)
{
    return data.size() >= 2 && offset <= data.size() - 2 && data[offset] == '\xFF' && data[offset + 1] == '\xFE';
}

static size_t read_offset(const std::string &data)
{
    size_t offset = 0;
    for (size_t i = 0; i < 4 && data.size() >= SIGNED_TEXT_OFFSET + 4; i++)
    {
        offset |= (size_t)(unsigned char)data[SIGNED_TEXT_OFFSET + i] << (8 * i);
    }
    return offset;
}

static std::string decode_utf16(const std::string &data, size_t start)
{
    std::string text;
    for (size_t i = start; i + 1 < data.size(); i += 2)
    {
        const unsigned int c = (unsigned char)data[i] | ((unsigned int)(unsigned char)data[i + 1] << 8);
        text += (c < 256) ? (char)c : '?';
    }
    return text;
}

static std::string decode_meta(const std::string &data)
{
    const size_t signed_offset = read_offset(data);
    if (has_utf16_mark(data, 0))
    {
        return decode_utf16(data, 2);
    }
    if (signed_offset != 0 && has_utf16_mark(data, signed_offset))
    {
        return decode_utf16(data, signed_offset + 2);
    }
    return data;
}

std::string ReadMetaValue(const std::string &data, const std::string &key)
{
    const std::string text = decode_meta(data);
    size_t start = 0;
    while (start < text.size())
    {
        size_t end = text.find_first_of(std::string("\r\n\0", 3), start);
        end = (end == std::string::npos) ? text.size() : end;
        const std::string line = text.substr(start, end - start);
        const size_t equals = line.find('=');
        if (equals != std::string::npos && EqualsIgnoreCase(Trim(line.substr(0, equals)), key))
        {
            return Trim(line.substr(equals + 1));
        }
        start = end + 1;
    }
    return "";
}

bool IsTitleFolder(const std::string &name)
{
    return name.size() == 8 && name.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos && !EqualsIgnoreCase(name, DASHBOARD_FOLDER);
}

unsigned int FileBlocks(unsigned long long size)
{
    return (unsigned int)((size + SAVE_BLOCK_SIZE - 1) / SAVE_BLOCK_SIZE);
}

std::string DescribeBlocks(unsigned long long blocks)
{
    if (blocks > BLOCKS_SHOWN_MAX)
    {
        return Translated("50,000+ blocks");
    }
    return (blocks == 1) ? Translated("1 block") : FormatText(Translated("%u blocks"), (unsigned int)blocks);
}
