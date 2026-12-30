#include "file_names.h"
#include <gtest/gtest.h>

TEST(FileNames, InUtf8AreToldFromLatin1)
{
    EXPECT_TRUE(IsUtf8("plain"));
    EXPECT_TRUE(IsUtf8("\xE6\x97\xA5.txt"));
    EXPECT_FALSE(IsUtf8("Caf\xE9.txt"));
}

TEST(FileNames, ConvertsBothWays)
{
    bool exact = false;
    std::string all;
    for (int c = 1; c < 256; c++)
    {
        all += (char)c;
    }
    EXPECT_EQ(all, Utf8ToLatin1(Latin1ToUtf8(all), exact));
    EXPECT_TRUE(exact);
    EXPECT_EQ("caf\xC3\xA9", Latin1ToUtf8("caf\xE9"));
}

TEST(FileNames, MarksWhatCantBeConverted)
{
    bool exact = true;
    EXPECT_EQ("??.txt", Utf8ToLatin1("\xE6\x97\xA5\xE6\x9C\xAC.txt", exact));
    EXPECT_FALSE(exact);
    EXPECT_EQ("?", Utf8ToLatin1("\xF0\x9F\x98\x80", exact));
    EXPECT_EQ("a?", Utf8ToLatin1("a\xC3", exact));
    EXPECT_FALSE(exact);
}

TEST(FileNames, KeepOtherCharactersAsCodes)
{
    EXPECT_EQ("<65E5672C>.txt", NameFromUtf8("\xE6\x97\xA5\xE6\x9C\xAC.txt"));
    EXPECT_EQ("<042F>caf\xE9<D83DDE00>",
              NameFromUtf8("\xD0\xAF"
                           "caf\xC3\xA9"
                           "\xF0\x9F\x98\x80"));
}

TEST(FileNames, AreTheSameFromCodes)
{
    const std::string utf8 = "\xE6\x97\xA5\\"
                             "caf\xC3\xA9\\"
                             "\xF0\x9F\x98\x80\xD0\xAF.txt";
    EXPECT_EQ(utf8, NameToUtf8(NameFromUtf8(utf8)));
}

TEST(FileNames, LeaveOtherBracketsAlone)
{
    EXPECT_EQ("<b>", NameToUtf8("<b>"));
    EXPECT_EQ("<0041>", NameToUtf8("<0041>"));
    EXPECT_EQ("<>", NameToUtf8("<>"));
    EXPECT_EQ("<65E5", NameToUtf8("<65E5"));
}

TEST(FileNames, FatHoldsOtherCharacters)
{
    std::string longest = "<";
    for (size_t i = 0; i < FAT_NAME_MAX; i++)
    {
        longest += "65E5";
    }
    EXPECT_TRUE(IsValidFatName("<65E5672C>.txt"));
    EXPECT_TRUE(IsValidFatName(longest + ">"));
    EXPECT_FALSE(IsValidFatName(longest + "65E5>"));
    EXPECT_FALSE(IsValidFatName("<0041>"));
}

TEST(FileNames, KnowsFatNames)
{
    EXPECT_TRUE(IsValidFatName("A long name, with spaces + more.tar.gz"));
    EXPECT_TRUE(IsValidFatName(std::string(255, 'x')));
    EXPECT_FALSE(IsValidFatName(std::string(256, 'x')));
    EXPECT_FALSE(IsValidFatName(""));
    EXPECT_FALSE(IsValidFatName("a:b"));
    EXPECT_FALSE(IsValidFatName("what?"));
    EXPECT_FALSE(IsValidFatName("end."));
    EXPECT_FALSE(IsValidFatName("end "));
    EXPECT_FALSE(IsValidFatName(".."));
}
