#include "ftp_replies.h"
#include "parse_error.h"
#include "remote_servers.h"
#include <gtest/gtest.h>

static const FtpListDate TODAY = {2026, 3};

static FtpListEntry parse_line(const std::string &line)
{
    FtpListEntry entry;
    EXPECT_TRUE(ParseFtpListLine(line, TODAY, entry)) << line;
    return entry;
}

TEST(FtpReplies, OneLineIsComplete)
{
    FtpReplyReader reader;
    EXPECT_TRUE(reader.Add("220 Welcome"));
    EXPECT_EQ(220, reader.Reply().code);
    EXPECT_EQ("Welcome", reader.Reply().text);
}

TEST(FtpReplies, SeveralLinesEndWithTheSameCode)
{
    FtpReplyReader reader;
    EXPECT_FALSE(reader.Add("211-Features:"));
    EXPECT_FALSE(reader.Add(" UTF8"));
    EXPECT_FALSE(reader.Add("200 isn't the end"));
    EXPECT_TRUE(reader.Add("211 End"));
    EXPECT_EQ("Features:\nUTF8\n200 isn't the end\nEnd", reader.Reply().text);
}

TEST(FtpReplies, TheNextOneStartsAgain)
{
    FtpReplyReader reader;
    reader.Add("230 Hello");
    EXPECT_TRUE(reader.Add("550 No"));
    EXPECT_EQ(550, reader.Reply().code);
    EXPECT_EQ("No", reader.Reply().text);
}

TEST(FtpReplies, WhatIsNoReplyHasNoCode)
{
    FtpReplyReader reader;
    EXPECT_TRUE(reader.Add("HTTP/1.1 400 Bad Request"));
    EXPECT_EQ(0, reader.Reply().code);
}

TEST(FtpReplies, PassivePortsWithAndWithoutBrackets)
{
    FtpAddress address;
    ASSERT_TRUE(ParsePassiveReply("Entering Passive Mode (192,168,0,2,4,1).", address));
    EXPECT_EQ(1025, address.port);
    ASSERT_TRUE(ParsePassiveReply("=127,0,0,1,15,160", address));
    EXPECT_EQ(4000, address.port);
    EXPECT_FALSE(ParsePassiveReply("Entering Passive Mode", address));
}

TEST(FtpReplies, FoldersWithQuotes)
{
    EXPECT_EQ("/E/Games", ParseFolderReply("\"/E/Games\" is the current folder."));
    EXPECT_EQ("/a \"b\"", ParseFolderReply("\"/a \"\"b\"\"\""));
    EXPECT_EQ("", ParseFolderReply("no folder"));
}

TEST(FtpLists, UnixFile)
{
    const FtpListEntry entry = parse_line("-rw-r--r--   1 user  group    5000000000 Feb  3 13:05 a  name with spaces.zip");
    EXPECT_EQ("a  name with spaces.zip", entry.name);
    EXPECT_EQ(5000000000ULL, entry.size);
    EXPECT_FALSE(entry.is_folder);
}

TEST(FtpLists, ATimeWithoutYearIsInThePast)
{
    EXPECT_EQ(2026, parse_line("-rw-r--r-- 1 u g 1 Feb  3 13:05 a").year);
    EXPECT_EQ(2025, parse_line("-rw-r--r-- 1 u g 1 Dec 28 13:05 a").year);
    EXPECT_EQ(2019, parse_line("-rw-r--r-- 1 u g 1 Dec 28  2019 a").year);
}

TEST(FtpLists, UnixFolderWithoutGroup)
{
    const FtpListEntry entry = parse_line("drwxr-xr-x 2 user 4096 Dec 28 2025 Games");
    EXPECT_TRUE(entry.is_folder);
    EXPECT_EQ("Games", entry.name);
}

TEST(FtpLists, LinksLoseTheirTarget)
{
    EXPECT_EQ("latest", parse_line("lrwxrwxrwx 1 u g 7 Jan 1 2026 latest -> v1.2").name);
}

TEST(FtpLists, LinksAreMarked)
{
    EXPECT_TRUE(parse_line("lrwxrwxrwx 1 u g 7 Jan 1 2026 latest -> v1.2").is_link);
    EXPECT_FALSE(parse_line("drwxr-xr-x 2 u g 4096 Jan 1 2026 v1.2").is_link);
}

TEST(FtpLists, TimesCanBeShort)
{
    EXPECT_EQ(5, parse_line("-rw-r--r-- 1 u g 100 Feb 3 1:5 a").minute);
    FtpListEntry entry;
    EXPECT_FALSE(ParseFtpListLine("12-28-26 5: 10 a", TODAY, entry));
}

TEST(FtpLists, WindowsLines)
{
    const FtpListEntry folder = parse_line("12-28-26  01:05PM       <DIR>          My Games");
    EXPECT_TRUE(folder.is_folder);
    EXPECT_EQ("My Games", folder.name);
    EXPECT_EQ(13, folder.hour);
    const FtpListEntry file = parse_line("01-02-1999  12:30AM                 1234 file.txt");
    EXPECT_EQ(1234u, file.size);
    EXPECT_EQ(1999, file.year);
    EXPECT_EQ(0, file.hour);
}

TEST(FtpLists, OurOwnLines)
{
    FtpListEntry entry = parse_line("-rw-r--r-- 1 u g 77 Feb  3 13:05 a b");
    const std::string line = FormatFtpListLine(entry, TODAY.year);
    EXPECT_EQ("a b", parse_line(line.substr(0, line.size() - 2)).name);
}

TEST(FtpLists, OtherLinesAreNoEntries)
{
    FtpListEntry entry;
    EXPECT_FALSE(ParseFtpListLine("total 12", TODAY, entry));
    EXPECT_FALSE(ParseFtpListLine("", TODAY, entry));
    EXPECT_FALSE(ParseFtpListLine("drwxr-xr-x 2 u g 4096 Dec 28 2025 ..", TODAY, entry));
}

TEST(FtpPaths, JoinAndParent)
{
    EXPECT_EQ("/E", JoinFtpPath("/", "E"));
    EXPECT_EQ("/E/Games", JoinFtpPath("/E", "Games"));
    EXPECT_EQ("/E", ParentFtpPath("/E/Games"));
    EXPECT_EQ("/", ParentFtpPath("/E"));
    EXPECT_EQ("Games", FtpFileName("/E/Games"));
}

static JsonValue parse(const char *text)
{
    JsonValue document;
    ParseError error;
    EXPECT_TRUE(ParseJson(text, document, error)) << error.message;
    return document;
}

TEST(RemoteServers, AreReadAsTheyWereWritten)
{
    RemoteServer server;
    server.name = "Living room";
    server.host = "192.168.0.2";
    server.is_passive = false;
    server.local_folder = "P:\\Games";
    JsonValue document = JsonValue::Object();
    WriteRemoteServers(std::vector<RemoteServer>(1, server), document);
    const std::vector<RemoteServer> read = ReadRemoteServers(document);
    ASSERT_EQ(1u, read.size());
    EXPECT_TRUE(server == read[0]);
}

TEST(RemoteServers, NeedAHost)
{
    EXPECT_TRUE(ReadRemoteServers(parse(R"({"servers": [{"name": "x"}, 5]})")).empty());
}

TEST(RemoteServers, AreCalledLikeTheirHostWithoutAName)
{
    EXPECT_EQ("nas", ReadRemoteServers(parse(R"({"servers": [{"host": "nas"}]})"))[0].name);
}

TEST(RemoteServers, TakenNamesGetANumber)
{
    std::vector<RemoteServer> servers(2);
    servers[0].name = "Xbox";
    servers[1].name = "xbox (2)";
    EXPECT_EQ("Xbox (3)", FreeServerName(servers, "Xbox"));
    EXPECT_EQ("PC", FreeServerName(servers, "PC"));
}
