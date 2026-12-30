#include "packed_textures.h"
#include <gtest/gtest.h>

typedef std::vector<unsigned char> PackedFile;

static const size_t PACKED_HEADER = 2048;

static void put(PackedFile &file, size_t offset, unsigned int value)
{
    for (int i = 0; i < 4; i++)
    {
        file[offset + i] = (unsigned char)(value >> (8 * i));
    }
}

static PackedFile empty_packed_file()
{
    PackedFile file(PACKED_HEADER + 8192);
    put(file, 0, 0x30525058);
    put(file, 8, PACKED_HEADER);
    put(file, 12, 0xFFFFFFFF);
    return file;
}

static void put_texture(PackedFile &file, size_t place, const unsigned int fields[5])
{
    for (int i = 0; i < 5; i++)
    {
        put(file, place + i * 4, fields[i]);
    }
    put(file, place + 20, 0xFFFFFFFF);
}

TEST(PackedTextures, ListsEveryTexture)
{
    PackedFile file = empty_packed_file();
    const unsigned int first[] = {0x40001, 0, 0, 0x05510629, 0};           // 32x32 A8R8G8B8
    const unsigned int second[] = {0x40001, 4096, 0, 0x06510C29, 0};       // 32x64 DXT1
    put_texture(file, 12, first);
    put_texture(file, 32, second);
    const std::vector<PackedTexture> textures = ListPackedTextures(file);
    ASSERT_EQ(2u, textures.size());
    EXPECT_EQ(32u, textures[0].width);
    EXPECT_EQ(4096u, textures[0].byte_count);
    EXPECT_EQ(64u, textures[1].height);
    EXPECT_EQ(PACKED_HEADER + 4096, textures[1].offset);
    EXPECT_EQ(1024u, textures[1].byte_count);
}

TEST(PackedTextures, HaveAnySizeWhenLinear)
{
    PackedFile file = empty_packed_file();
    const unsigned int linear[] = {0x40001, 0, 0, 0x00011229, (3u << 24) | (19u << 12) | 49u}; // 50x20, 256 bytes a row
    put_texture(file, 12, linear);
    const std::vector<PackedTexture> textures = ListPackedTextures(file);
    ASSERT_EQ(1u, textures.size());
    EXPECT_TRUE(textures[0].is_linear);
    EXPECT_EQ(50u, textures[0].width);
    EXPECT_EQ(20u, textures[0].height);
    EXPECT_EQ(5120u, textures[0].byte_count);
}

TEST(PackedTextures, SkipOtherResources)
{
    PackedFile file = empty_packed_file();
    const unsigned int texture[] = {0x40001, 0, 0, 0x05510629, 0};
    put_texture(file, 24, texture);
    put(file, 12, 0x00001); // A vertex buffer
    EXPECT_EQ(1u, ListPackedTextures(file).size());
}

TEST(PackedTextures, LeaveOutWhatIsNotInTheFile)
{
    PackedFile file = empty_packed_file();
    const unsigned int texture[] = {0x40001, 8000, 0, 0x05510629, 0};
    put_texture(file, 12, texture);
    EXPECT_TRUE(ListPackedTextures(file).empty());
}

TEST(PackedTextures, LeaveOutUnknownFormats)
{
    PackedFile file = empty_packed_file();
    const unsigned int texture[] = {0x40001, 0, 0, 0x05513329, 0};
    put_texture(file, 12, texture);
    EXPECT_TRUE(ListPackedTextures(file).empty());
}

TEST(PackedTextures, AreOnlyInPackedFiles)
{
    EXPECT_TRUE(ListPackedTextures(PackedFile()).empty());
    EXPECT_TRUE(ListPackedTextures(PackedFile(4096)).empty());
}
