#include "picture_size.h"
#include <string.h>

// Numbers past the end are 0
class PictureBytes
{
  public:
    PictureBytes(const unsigned char *data, size_t size) : m_data(data), m_size(size)
    {
    }
    unsigned int Byte(size_t offset) const
    {
        return (offset < m_size) ? m_data[offset] : 0;
    }
    unsigned int BigWord(size_t offset) const
    {
        return Byte(offset) << 8 | Byte(offset + 1);
    }
    unsigned int BigDword(size_t offset) const
    {
        return BigWord(offset) << 16 | BigWord(offset + 2);
    }
    unsigned int Word(size_t offset) const
    {
        return Byte(offset) | Byte(offset + 1) << 8;
    }
    unsigned int Dword(size_t offset) const
    {
        return Word(offset) | Word(offset + 2) << 16;
    }
    bool StartsWith(const char *text, size_t length) const
    {
        return length <= m_size && memcmp(m_data, text, length) == 0;
    }
    size_t Size() const
    {
        return m_size;
    }

  private:
    const unsigned char *m_data;
    size_t m_size;
};

// Its size is in the marker that starts the frame, after others of any length
static PictureSize read_jpg_size(const PictureBytes &bytes)
{
    PictureSize picture = {0, 0};
    size_t marker = 2;
    while (marker + 9 <= bytes.Size() && bytes.Byte(marker) == 0xFF)
    {
        const unsigned int kind = bytes.Byte(marker + 1);
        const bool is_table = kind == 0xC4 || kind == 0xC8 || kind == 0xCC;
        if (kind >= 0xC0 && kind <= 0xCF && !is_table)
        {
            picture.height = bytes.BigWord(marker + 5);
            picture.width = bytes.BigWord(marker + 7);
            break;
        }
        marker += (kind == 0xFF) ? 1 : 2 + bytes.BigWord(marker + 2);
    }
    return picture;
}

static PictureSize read_bmp_size(const PictureBytes &bytes)
{
    const unsigned int old_header_size = 12;
    PictureSize picture = {bytes.Dword(18), bytes.Dword(22)};
    if (bytes.Dword(14) == old_header_size)
    {
        picture.width = bytes.Word(18);
        picture.height = bytes.Word(20);
    }
    // Negative when its rows go from top to bottom
    if ((picture.height & 0x80000000) != 0)
    {
        picture.height = 0 - picture.height;
    }
    return picture;
}

// It has no mark of its own, so everything in its header has to make sense
static bool is_tga(const PictureBytes &bytes)
{
    const unsigned int kind = bytes.Byte(2) & ~8u; // 8: packed
    const unsigned int bits = bytes.Byte(16);
    const bool has_known_bits = bits == 8 || bits == 15 || bits == 16 || bits == 24 || bits == 32;
    return bytes.Size() > 18 && bytes.Byte(1) <= 1 && kind >= 1 && kind <= 3 && has_known_bits;
}

bool ReadPictureSize(const unsigned char *data, size_t size, PictureSize &picture)
{
    const PictureBytes bytes(data, size);
    picture.width = 0;
    picture.height = 0;
    if (bytes.StartsWith("\x89PNG", 4))
    {
        picture.width = bytes.BigDword(16);
        picture.height = bytes.BigDword(20);
    }
    else if (bytes.StartsWith("\xFF\xD8", 2))
    {
        picture = read_jpg_size(bytes);
    }
    else if (bytes.StartsWith("BM", 2))
    {
        picture = read_bmp_size(bytes);
    }
    else if (bytes.StartsWith("DDS ", 4))
    {
        picture.width = bytes.Dword(16);
        picture.height = bytes.Dword(12);
    }
    else if (is_tga(bytes))
    {
        picture.width = bytes.Word(12);
        picture.height = bytes.Word(14);
    }
    return picture.width > 0 && picture.height > 0;
}
