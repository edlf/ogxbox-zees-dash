#include "save_meta.h"
#include <gtest/gtest.h>

static std::string utf16(const std::string &text)
{
    std::string data = "\xFF\xFE";
    for (size_t i = 0; i < text.size(); i++)
    {
        data += text[i];
        data += '\0';
    }
    return data;
}

TEST(SaveMeta, ReadsPlainAndUtf16Text)
{
    EXPECT_EQ("Halo", ReadMetaValue("TitleName=Halo\r\n", "TitleName"));
    EXPECT_EQ("Halo", ReadMetaValue(utf16("[default]\r\nTitleName=Halo\r\n[JP]\r\nTitleName=Other\r\n"), "TitleName"));
    EXPECT_EQ("1", ReadMetaValue(utf16("Name=A = B\r\nNoCopy=1\r\n"), "NoCopy"));
    EXPECT_EQ("A = B", ReadMetaValue(utf16("Name=A = B\r\nNoCopy=1\r\n"), "Name"));
}

TEST(SaveMeta, KeepsLatinCharactersOnly)
{
    std::string data = utf16("Name=x");
    data += std::string("\xE9\x00\x42\x30", 4);
    EXPECT_EQ("x\xE9?", ReadMetaValue(data, "Name"));
}

TEST(SaveMeta, ReadsSignedContent)
{
    std::string data(0x40, '\0');
    data[0x34] = 0x40;
    EXPECT_EQ("Map pack", ReadMetaValue(data + utf16("Name=Map pack\r\n"), "Name"));
}

TEST(SaveMeta, SurvivesDamagedFiles)
{
    EXPECT_EQ("", ReadMetaValue("", "Name"));
    EXPECT_EQ("", ReadMetaValue("\xFF", "Name"));
    EXPECT_EQ("", ReadMetaValue("\xFF\xFE\x4E", "Name"));
    EXPECT_EQ("", ReadMetaValue(std::string(512, '\0'), "Name"));
    EXPECT_EQ("", ReadMetaValue(std::string(512, '\xFF'), "Name"));
    EXPECT_EQ("", ReadMetaValue("Name=\r\n", "Name"));
}

TEST(SaveMeta, KnowsTitleFolders)
{
    EXPECT_TRUE(IsTitleFolder("4d530004"));
    EXPECT_TRUE(IsTitleFolder("4D530004"));
    EXPECT_FALSE(IsTitleFolder("fffe0000"));
    EXPECT_FALSE(IsTitleFolder("FFFE0000"));
    EXPECT_FALSE(IsTitleFolder("4d53000"));
    EXPECT_FALSE(IsTitleFolder("backup00"));
}

TEST(SaveMeta, CountsBlocks)
{
    EXPECT_EQ(0u, FileBlocks(0));
    EXPECT_EQ(1u, FileBlocks(1));
    EXPECT_EQ(1u, FileBlocks(16384));
    EXPECT_EQ(2u, FileBlocks(16385));
    EXPECT_EQ("1 block", DescribeBlocks(1));
    EXPECT_EQ("50000 blocks", DescribeBlocks(50000));
    EXPECT_EQ("50,000+ blocks", DescribeBlocks(50001));
}
