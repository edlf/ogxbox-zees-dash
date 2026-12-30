#include "packed_textures.h"

static const unsigned int PACKED_MAGIC = 0x30525058; // XPR0
static const size_t FILE_HEADER_SIZE = 12;
static const size_t HEADER_SIZE_OFFSET = 8;

// Each resource starts with its kind and a count of 1
static const unsigned int KIND_TEXTURE = 4;
static const unsigned int KIND_SURFACE = 5;
static const size_t TEXTURE_SIZE = 20;
static const size_t SURFACE_SIZE = 24;
static const size_t OTHER_SIZE = 12;

static const unsigned int MIN_SIDE = 4; // Of those that aren't linear
static const unsigned int MAX_SIDE = 2048;

static unsigned int dword_at(const std::vector<unsigned char> &data, size_t offset)
{
    return data[offset] | (data[offset + 1] << 8) | (data[offset + 2] << 16) | ((unsigned int)data[offset + 3] << 24);
}

struct PixelFormat
{
    unsigned int pixels;
    unsigned int bits; // Of each pixel
    bool is_linear;
};

static const PixelFormat PIXEL_FORMATS[] = {
    {PACKED_L8, 8, false},
    {PACKED_A1R5G5B5, 16, false},
    {PACKED_X1R5G5B5, 16, false},
    {PACKED_A4R4G4B4, 16, false},
    {PACKED_R5G6B5, 16, false},
    {PACKED_A8R8G8B8, 32, false},
    {PACKED_X8R8G8B8, 32, false},
    {PACKED_DXT1, 4, false},
    {PACKED_DXT3, 8, false},
    {PACKED_DXT5, 8, false},
    {PACKED_LINEAR_A1R5G5B5, 16, true},
    {PACKED_LINEAR_R5G6B5, 16, true},
    {PACKED_LINEAR_A8R8G8B8, 32, true},
    {PACKED_LINEAR_L8, 8, true},
    {PACKED_A8, 8, false},
    {PACKED_A8L8, 16, false},
    {PACKED_LINEAR_X1R5G5B5, 16, true},
    {PACKED_LINEAR_A4R4G4B4, 16, true},
    {PACKED_LINEAR_X8R8G8B8, 32, true},
};

static const PixelFormat *find_format(unsigned int pixels)
{
    for (size_t i = 0; i < sizeof(PIXEL_FORMATS) / sizeof(PIXEL_FORMATS[0]); i++)
    {
        if (PIXEL_FORMATS[i].pixels == pixels)
        {
            return &PIXEL_FORMATS[i];
        }
    }
    return NULL;
}

static size_t linear_pitch(unsigned int size)
{
    return ((size >> 24) + 1) * 64;
}

PackedTexture DescribePackedTexture(unsigned int format, unsigned int size)
{
    PackedTexture texture = {0};
    texture.format = format;
    texture.size = size;
    texture.pixels = (format >> 8) & 0xFF;
    const PixelFormat *const pixel_format = find_format(texture.pixels);
    texture.is_linear = pixel_format != NULL && pixel_format->is_linear;
    if (texture.is_linear)
    {
        texture.width = (size & 0xFFF) + 1;
        texture.height = ((size >> 12) & 0xFFF) + 1;
        texture.byte_count = linear_pitch(size) * texture.height;
        return texture;
    }
    texture.width = 1u << ((format >> 20) & 15);
    texture.height = 1u << ((format >> 24) & 15);
    texture.byte_count = (pixel_format != NULL) ? (size_t)texture.width * texture.height * pixel_format->bits / 8 : 0;
    return texture;
}

static bool can_be_shown(const PackedTexture &texture)
{
    const PixelFormat *const format = find_format(texture.pixels);
    const bool is_cube = (texture.format & 4) != 0;
    const unsigned int dimensions = (texture.format >> 4) & 15;
    if (format == NULL || is_cube || dimensions != 2 || texture.width > MAX_SIDE || texture.height > MAX_SIDE)
    {
        return false;
    }
    return texture.is_linear ? texture.width * format->bits / 8 <= linear_pitch(texture.size) : texture.width >= MIN_SIDE && texture.height >= MIN_SIDE;
}

// The offset is within the pixels
static PackedTexture read_texture(const std::vector<unsigned char> &file, size_t place)
{
    PackedTexture texture = DescribePackedTexture(dword_at(file, place + 12), dword_at(file, place + 16));
    texture.common = dword_at(file, place);
    texture.offset = dword_at(file, place + 4);
    return texture;
}

std::vector<PackedTexture> ListPackedTextures(const std::vector<unsigned char> &file)
{
    std::vector<PackedTexture> textures;
    const bool is_packed = file.size() > FILE_HEADER_SIZE && dword_at(file, 0) == PACKED_MAGIC;
    const size_t header_size = is_packed ? dword_at(file, HEADER_SIZE_OFFSET) : 0;
    if (header_size > file.size())
    {
        return textures;
    }
    size_t place = FILE_HEADER_SIZE;
    // What isn't a resource is the end, or a program's own data
    while (place + SURFACE_SIZE <= header_size && (dword_at(file, place) & 0xFFFF) == 1)
    {
        const unsigned int kind = (dword_at(file, place) >> 16) & 7;
        PackedTexture texture = read_texture(file, place);
        const size_t room = file.size() - header_size;
        if (kind == KIND_TEXTURE && can_be_shown(texture) && texture.offset <= room && texture.byte_count <= room - texture.offset)
        {
            texture.offset += header_size;
            textures.push_back(texture);
        }
        place += (kind == KIND_TEXTURE) ? TEXTURE_SIZE : (kind == KIND_SURFACE) ? SURFACE_SIZE : OTHER_SIZE;
    }
    return textures;
}

size_t SwizzledIndex(size_t x, size_t y, const PackedTexture &texture)
{
    size_t index = 0;
    size_t place = 1;
    for (size_t bit = 1; bit < texture.width || bit < texture.height; bit *= 2)
    {
        if (bit < texture.width)
        {
            index += (x & bit) ? place : 0;
            place *= 2;
        }
        if (bit < texture.height)
        {
            index += (y & bit) ? place : 0;
            place *= 2;
        }
    }
    return index;
}
