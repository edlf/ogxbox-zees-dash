#include "ftp_protocol.h"
#include <gtest/gtest.h>

TEST(FtpProtocol, SplitsCommands)
{
    const FtpCommand command = ParseFtpCommand("retr My game.xbe");
    EXPECT_EQ("RETR", command.verb);
    EXPECT_EQ("My game.xbe", command.argument);
    EXPECT_EQ("", ParseFtpCommand("NOOP").argument);
}

TEST(FtpProtocol, ReadsAddresses)
{
    FtpAddress address;
    ASSERT_TRUE(ParseFtpAddress("192,168,0,2,4,1", address));
    EXPECT_EQ(168, address.ip[1]);
    EXPECT_EQ(1025, address.port);
    EXPECT_EQ("192,168,0,2,4,1", FormatFtpAddress(address));
    EXPECT_FALSE(ParseFtpAddress("192,168,0,2,4", address));
    EXPECT_FALSE(ParseFtpAddress("192,168,0,2,4,1,9", address));
    EXPECT_FALSE(ParseFtpAddress("192,168,0,256,4,1", address));
    EXPECT_FALSE(ParseFtpAddress("192,168,0,2,0,0", address));
}

TEST(FtpProtocol, ReadsOffsets)
{
    unsigned long long offset = 0;
    ASSERT_TRUE(ParseFtpOffset("5000000000", offset));
    EXPECT_EQ(5000000000ull, offset);
    EXPECT_FALSE(ParseFtpOffset("-1", offset));
    EXPECT_FALSE(ParseFtpOffset("", offset));
    EXPECT_FALSE(ParseFtpOffset("99999999999999999999", offset));
    EXPECT_FALSE(ParseFtpOffset("12x", offset));
    EXPECT_EQ(5000000000ull, offset);
}

TEST(FtpProtocol, QuotesPaths)
{
    EXPECT_EQ("\"/E/a\"\"b\"", QuoteFtpPath("/E/a\"b"));
}

TEST(FtpProtocol, ListsLikeLs)
{
    const FtpListEntry file = {"a b.bin", false, 6000000000ull, 2004, 3, 7, 9, 5};
    EXPECT_EQ("-rwxrwxrwx 1 xbox xbox 6000000000 Mar  7 09:05 a b.bin\r\n", FormatFtpListLine(file, 2004));
    EXPECT_EQ("-rwxrwxrwx 1 xbox xbox 6000000000 Mar  7  2004 a b.bin\r\n", FormatFtpListLine(file, 2005));
}

TEST(FtpQuotedPath, IsSplitFromWhatFollows)
{
    std::string path;
    std::string rest;
    EXPECT_TRUE(SplitQuotedPath("\"/E/My game/default.xbe\" New title", path, rest));
    EXPECT_EQ("/E/My game/default.xbe", path);
    EXPECT_EQ("New title", rest);
}

TEST(FtpQuotedPath, NeedsBothQuotes)
{
    std::string path;
    std::string rest;
    EXPECT_FALSE(SplitQuotedPath("/E/default.xbe New title", path, rest));
    EXPECT_FALSE(SplitQuotedPath("\"/E/default.xbe New title", path, rest));
    EXPECT_FALSE(SplitQuotedPath("", path, rest));
}
