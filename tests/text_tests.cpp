#include "text_utils.h"
#include <gtest/gtest.h>

TEST(Text, ComparesWithoutCase)
{
    EXPECT_TRUE(EqualsIgnoreCase("LaunchDVD", "launchdvd"));
    EXPECT_FALSE(EqualsIgnoreCase("LaunchDVD", "LaunchDV"));
    EXPECT_TRUE(EndsWithIgnoreCase("E:\\Game\\DEFAULT.XBE", ".xbe"));
    EXPECT_FALSE(EndsWithIgnoreCase("xbe", ".xbe"));
}

TEST(Text, TrimsOnlyTheEnds)
{
    EXPECT_EQ("a b", Trim(" \t a b\r\n"));
    EXPECT_EQ("", Trim(" \n "));
}

TEST(Text, ReadsNumbersWithinLimits)
{
    EXPECT_EQ(21, ParseInt(" 21 ", 5, 1, 65535));
    EXPECT_EQ(5, ParseInt("0", 5, 1, 65535));
    EXPECT_EQ(5, ParseInt("65536", 5, 1, 65535));
    EXPECT_EQ(5, ParseInt("12a", 5, 1, 65535));
    EXPECT_EQ(5, ParseInt("99999999999999", 5, 1, 65535));
    EXPECT_EQ(-3, ParseInt("-3", 5, -10, 10));
    EXPECT_EQ(5, ParseInt("-", 5, -10, 10));
}

TEST(Text, FormatsSizes)
{
    EXPECT_EQ("0 B", FormatSize(0));
    EXPECT_EQ("1023 B", FormatSize(1023));
    EXPECT_EQ("1.0 KB", FormatSize(1024));
    EXPECT_EQ("1.5 MB", FormatSize(1536 * 1024));
    EXPECT_EQ("2.0 TB", FormatSize(2ull << 40));
}

TEST(Text, LongFormattedTextIsCut)
{
    EXPECT_EQ(1023u, FormatText("%s", std::string(5000, 'x').c_str()).size());
}
