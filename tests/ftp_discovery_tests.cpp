#include "ftp_discovery.h"
#include <gtest/gtest.h>

static DiscoveredServer sample_server()
{
    DiscoveredServer server = {"Living room", "xbox", "secret", 21, true};
    return server;
}

TEST(FtpDiscovery, AnswersWithEverythingNeededToConnect)
{
    EXPECT_EQ("Living room;xbox;secret;21;1", FormatDiscoveryAnswer(sample_server()));
}

TEST(FtpDiscovery, ReadsItsOwnAnswer)
{
    DiscoveredServer server;
    ASSERT_TRUE(ParseDiscoveryAnswer(FormatDiscoveryAnswer(sample_server()), server));
    EXPECT_EQ("Living room", server.name);
    EXPECT_EQ("xbox", server.user);
    EXPECT_EQ("secret", server.password);
    EXPECT_EQ(21, server.port);
    EXPECT_TRUE(server.boost);
}

TEST(FtpDiscovery, KeepsTheNameInOneField)
{
    DiscoveredServer server = sample_server();
    server.name = "A;B";
    EXPECT_EQ("A,B;xbox;secret;21;1", FormatDiscoveryAnswer(server));
}

TEST(FtpDiscovery, IgnoresOtherPackets)
{
    DiscoveredServer server;
    EXPECT_FALSE(ParseDiscoveryAnswer("ping", server));
    EXPECT_FALSE(ParseDiscoveryAnswer("a;b;c;port;1", server));
}
