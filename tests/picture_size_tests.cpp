#include "picture_size.h"
#include <gtest/gtest.h>
#include <string>

static std::string size_of(const std::string &data)
{
    PictureSize picture;
    if (!ReadPictureSize((const unsigned char *)data.data(), data.size(), picture))
    {
        return "none";
    }
    return std::to_string(picture.width) + "x" + std::to_string(picture.height);
}

TEST(PictureSize, Png)
{
    EXPECT_EQ("640x480", size_of(std::string("\x89PNG\r\n\x1A\n\0\0\0\rIHDR\0\0\x02\x80\0\0\x01\xE0", 24)));
}

TEST(PictureSize, JpgAfterOtherMarkers)
{
    const std::string exif("\xFF\xD8\xFF\xE1\0\x06"
                           "abcd",
                           10);
    const std::string table("\xFF\xC4\0\x03z", 5);
    const std::string frame("\xFF\xC2\0\x11\x08\x01\xE0\x02\x80\x03", 10);
    EXPECT_EQ("640x480", size_of(exif + table + frame));
}

TEST(PictureSize, BmpFromTheTopDown)
{
    std::string bmp(54, '\0');
    bmp.replace(0, 2, "BM");
    bmp[14] = 40;
    bmp.replace(18, 8, std::string("\x80\x02\0\0\x20\xFE\xFF\xFF", 8));
    EXPECT_EQ("640x480", size_of(bmp));
}

TEST(PictureSize, PackedTga)
{
    std::string tga(20, '\0');
    tga[2] = 10;
    tga.replace(12, 4, std::string("\x80\x02\xE0\x01", 4));
    tga[16] = 24;
    EXPECT_EQ("640x480", size_of(tga));
}

TEST(PictureSize, OthersHaveNone)
{
    EXPECT_EQ("none", size_of(""));
    EXPECT_EQ("none", size_of("GIF89a"));
    EXPECT_EQ("none", size_of("\xFF\xD8"));
}
