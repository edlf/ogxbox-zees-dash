#include "packed_bitmap.h"
#include "packed_textures.h"
#include <stddef.h>
#include <string.h>

static const size_t BLOCK_SIDE = 4;

static const size_t BITMAP_HEADER_SIZE = 54;
static const size_t BITMAP_PIXEL_SIZE = 3;

typedef std::vector<unsigned char> Bytes;

struct Color
{
    int blue;
    int green;
    int red;
};

static unsigned int dword_at(const unsigned char *data)
{
    return data[0] | (data[1] << 8) | (data[2] << 16) | ((unsigned int)data[3] << 24);
}

static void put_dword(Bytes &data, size_t offset, size_t value)
{
    for (int i = 0; i < 4; i++)
    {
        data[offset + i] = (unsigned char)(value >> (8 * i));
    }
}

class Bitmap
{
  public:
    Bitmap(size_t width, size_t height) : m_width(width), m_height(height), m_bytes(BITMAP_HEADER_SIZE + width * height * BITMAP_PIXEL_SIZE)
    {
        m_bytes[0] = 'B';
        m_bytes[1] = 'M';
        put_dword(m_bytes, 2, m_bytes.size());
        put_dword(m_bytes, 10, BITMAP_HEADER_SIZE);
        put_dword(m_bytes, 14, 40); // The second header's size
        put_dword(m_bytes, 18, width);
        put_dword(m_bytes, 22, height);
        m_bytes[26] = 1; // Plane
        m_bytes[28] = 24;
        put_dword(m_bytes, 34, width * height * BITMAP_PIXEL_SIZE);
    }
    // From the top; the file is from the bottom
    void Set(size_t x, size_t y, const Color &color)
    {
        unsigned char *const pixel = &m_bytes[BITMAP_HEADER_SIZE + ((m_height - 1 - y) * m_width + x) * BITMAP_PIXEL_SIZE];
        pixel[0] = (unsigned char)color.blue;
        pixel[1] = (unsigned char)color.green;
        pixel[2] = (unsigned char)color.red;
    }
    const Bytes &File() const
    {
        return m_bytes;
    }

  private:
    size_t m_width;
    size_t m_height;
    Bytes m_bytes;
};

static Color color_of_565(unsigned int value)
{
    const int red = (value >> 11) & 31;
    const int green = (value >> 5) & 63;
    const int blue = value & 31;
    const Color color = {blue * 255 / 31, green * 255 / 63, red * 255 / 31};
    return color;
}

static Color mix(const Color &a, const Color &b, int weight_a, int weight_b)
{
    const int sum = weight_a + weight_b;
    const Color color = {
        (a.blue * weight_a + b.blue * weight_b) / sum, (a.green * weight_a + b.green * weight_b) / sum, (a.red * weight_a + b.red * weight_b) / sum};
    return color;
}

// DXT1's three color blocks have black as the fourth; the others never do
static void draw_block(const unsigned char *block, bool may_have_black, size_t left, size_t top, Bitmap &bitmap)
{
    const unsigned int first = block[0] | (block[1] << 8);
    const unsigned int second = block[2] | (block[3] << 8);
    const Color black = {0, 0, 0};
    Color colors[4] = {color_of_565(first), color_of_565(second), black, black};
    const bool has_four = first > second || !may_have_black;
    colors[2] = has_four ? mix(colors[0], colors[1], 2, 1) : mix(colors[0], colors[1], 1, 1);
    colors[3] = has_four ? mix(colors[0], colors[1], 1, 2) : black;
    const unsigned int indexes = dword_at(block + 4);
    for (size_t i = 0; i < BLOCK_SIDE * BLOCK_SIDE; i++)
    {
        bitmap.Set(left + i % BLOCK_SIDE, top + i / BLOCK_SIDE, colors[(indexes >> (2 * i)) & 3]);
    }
}

static void draw_swizzled(const unsigned char *pixels, const PackedTexture &texture, Bitmap &bitmap)
{
    for (size_t i = 0; i < (size_t)texture.width * texture.height; i++)
    {
        const size_t x = i % texture.width;
        const size_t y = i / texture.width;
        const unsigned char *const pixel = pixels + SwizzledIndex(x, y, texture) * 4;
        const Color color = {pixel[0], pixel[1], pixel[2]};
        bitmap.Set(x, y, color);
    }
}

Bytes MakeBitmapOfPacked(const Bytes &packed)
{
    if (packed.size() > BITMAP_HEADER_SIZE && packed[0] == 'B' && packed[1] == 'M')
    {
        return packed;
    }
    const std::vector<PackedTexture> textures = ListPackedTextures(packed);
    if (textures.empty())
    {
        return Bytes();
    }
    const PackedTexture &texture = textures[0];
    const unsigned char *const pixels = &packed[texture.offset];
    const bool is_plain = texture.pixels == PACKED_A8R8G8B8 || texture.pixels == PACKED_X8R8G8B8;
    const bool has_alpha_blocks = texture.pixels == PACKED_DXT3 || texture.pixels == PACKED_DXT5;
    if (!is_plain && !has_alpha_blocks && texture.pixels != PACKED_DXT1)
    {
        return Bytes();
    }

    Bitmap bitmap(texture.width, texture.height);
    if (is_plain)
    {
        draw_swizzled(pixels, texture, bitmap);
        return bitmap.File();
    }
    const size_t block_size = has_alpha_blocks ? 16 : 8;
    const size_t color_offset = has_alpha_blocks ? 8 : 0;
    for (size_t block = 0; block * block_size < texture.byte_count; block++)
    {
        const size_t column = block % (texture.width / BLOCK_SIDE);
        const size_t row = block / (texture.width / BLOCK_SIDE);
        draw_block(pixels + block * block_size + color_offset, !has_alpha_blocks, column * BLOCK_SIDE, row * BLOCK_SIDE, bitmap);
    }
    return bitmap.File();
}
