#include "packed_bitmap.h"
#include <gtest/gtest.h>

typedef std::vector<unsigned char> Bytes;

static const size_t HEADER_SIZE = 2048;
static const size_t BITMAP_HEADER = 54;

// 4x4 pixels
static Bytes packed_picture(unsigned char format, const Bytes &pixels)
{
    Bytes packed(HEADER_SIZE);
    const char magic[] = "XPR0";
    packed.assign(magic, magic + 4);
    packed.resize(HEADER_SIZE);
    packed[9] = HEADER_SIZE / 256;
    packed[12] = 1;
    packed[14] = 4; // A texture
    packed[24] = 0x29;
    packed[25] = format;
    packed[26] = 2 << 4;
    packed[27] = 2;
    packed.insert(packed.end(), pixels.begin(), pixels.end());
    return packed;
}

// From the top left
static Bytes pixel_of(const Bytes &bitmap, size_t x, size_t y)
{
    const size_t offset = BITMAP_HEADER + ((3 - y) * 4 + x) * 3;
    return Bytes(bitmap.begin() + offset, bitmap.begin() + offset + 3);
}

static Bytes color(unsigned char blue, unsigned char green, unsigned char red)
{
    const unsigned char bytes[] = {blue, green, red};
    return Bytes(bytes, bytes + 3);
}

TEST(PackedBitmap, IsAnOrdinaryBitmap)
{
    const Bytes bitmap = MakeBitmapOfPacked(packed_picture(0x0C, Bytes(8)));
    ASSERT_EQ(BITMAP_HEADER + 4 * 4 * 3, bitmap.size());
    EXPECT_EQ('B', bitmap[0]);
    EXPECT_EQ('M', bitmap[1]);
    EXPECT_EQ(4, bitmap[18]);
    EXPECT_EQ(4, bitmap[22]);
    EXPECT_EQ(24, bitmap[28]);
}

TEST(PackedBitmap, HasTheColorsOfADxt1Block)
{
    // Red and blue, one pixel of each and one of both mixtures
    const unsigned char block[] = {0x00, 0xF8, 0x1F, 0x00, 0xE4, 0x00, 0x00, 0x00};
    const Bytes bitmap = MakeBitmapOfPacked(packed_picture(0x0C, Bytes(block, block + 8)));
    ASSERT_FALSE(bitmap.empty());
    EXPECT_EQ(color(0, 0, 255), pixel_of(bitmap, 0, 0));
    EXPECT_EQ(color(255, 0, 0), pixel_of(bitmap, 1, 0));
    EXPECT_EQ(color(85, 0, 170), pixel_of(bitmap, 2, 0));
    EXPECT_EQ(color(170, 0, 85), pixel_of(bitmap, 3, 0));
}

TEST(PackedBitmap, PutsSwizzledPixelsInTheirPlace)
{
    Bytes pixels(4 * 4 * 4);
    pixels[1 * 4] = 10; // x 1, y 0
    pixels[2 * 4] = 20; // x 0, y 1
    pixels[4 * 4] = 30; // x 2, y 0
    const Bytes bitmap = MakeBitmapOfPacked(packed_picture(0x06, pixels));
    ASSERT_FALSE(bitmap.empty());
    EXPECT_EQ(10, pixel_of(bitmap, 1, 0)[0]);
    EXPECT_EQ(20, pixel_of(bitmap, 0, 1)[0]);
    EXPECT_EQ(30, pixel_of(bitmap, 2, 0)[0]);
}

TEST(PackedBitmap, StaysWhenItIsOneAlready)
{
    const Bytes bitmap = MakeBitmapOfPacked(packed_picture(0x0C, Bytes(8)));
    EXPECT_EQ(bitmap, MakeBitmapOfPacked(bitmap));
}

TEST(PackedBitmap, IsEmptyForWhatItDoesntKnow)
{
    EXPECT_TRUE(MakeBitmapOfPacked(Bytes()).empty());
    EXPECT_TRUE(MakeBitmapOfPacked(packed_picture(0x0C, Bytes(7))).empty());
    EXPECT_TRUE(MakeBitmapOfPacked(packed_picture(0x33, Bytes(64))).empty());
}
