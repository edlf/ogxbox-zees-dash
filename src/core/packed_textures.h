#ifndef PACKED_TEXTURES_H_
#define PACKED_TEXTURES_H_

// The textures in an Xbox packed resource (.xbx, .xpr, an xbe's title image).
// No XDK headers.

#include <stddef.h>
#include <vector>

// The graphics chip's numbers for them
enum PackedPixels
{
    PACKED_L8 = 0x00,
    PACKED_A1R5G5B5 = 0x02,
    PACKED_X1R5G5B5 = 0x03,
    PACKED_A4R4G4B4 = 0x04,
    PACKED_R5G6B5 = 0x05,
    PACKED_A8R8G8B8 = 0x06,
    PACKED_X8R8G8B8 = 0x07,
    PACKED_DXT1 = 0x0C,
    PACKED_DXT3 = 0x0E,
    PACKED_DXT5 = 0x0F,
    PACKED_LINEAR_A1R5G5B5 = 0x10,
    PACKED_LINEAR_R5G6B5 = 0x11,
    PACKED_LINEAR_A8R8G8B8 = 0x12,
    PACKED_LINEAR_L8 = 0x13,
    PACKED_A8 = 0x19,
    PACKED_A8L8 = 0x1A,
    PACKED_LINEAR_X1R5G5B5 = 0x1C,
    PACKED_LINEAR_A4R4G4B4 = 0x1D,
    PACKED_LINEAR_X8R8G8B8 = 0x1E
};

struct PackedTexture
{
    // As the chip takes them
    unsigned int common;
    unsigned int format;
    unsigned int size;

    unsigned int pixels; // A PackedPixels
    unsigned int width;
    unsigned int height;
    bool is_linear;     // Any size, and addressed in pixels
    size_t offset;      // In the file
    size_t byte_count;  // Of the largest level
};

// Only flat ones of a known format, all in the file: anything else could hang
// the graphics chip
std::vector<PackedTexture> ListPackedTextures(const std::vector<unsigned char> &file);

// Of one of those, from what the chip takes
PackedTexture DescribePackedTexture(unsigned int format, unsigned int size);

// The chip keeps pixels that aren't linear in an order that takes a bit of x and
// one of y in turn
size_t SwizzledIndex(size_t x, size_t y, const PackedTexture &texture);

#endif // PACKED_TEXTURES_H_
