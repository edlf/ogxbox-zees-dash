#include "factory_settings.h"
#include "net_settings.h"
#include "video_standard.h"
#include <gtest/gtest.h>
#include <string.h>

class NetBlock : public testing::Test
{
  protected:
    NetBlock()
    {
        memset(block, 0, sizeof(block));
    }
    void PutAddress(size_t at, int a, int b, int c, int d)
    {
        const unsigned char bytes[] = {(unsigned char)a, (unsigned char)b, (unsigned char)c, (unsigned char)d};
        memcpy(block + at, bytes, sizeof(bytes));
    }
    unsigned char block[NET_BLOCK_SIZE];
};

static NetSettings fixed_settings()
{
    const NetSettings settings = {false, 0xC0A80032, 0xFFFFFF00, 0xC0A80001, false, 0x08080808, 0};
    return settings;
}

TEST_F(NetBlock, AnEmptyOneIsAutomatic)
{
    const NetSettings settings = ReadNetSettings(block);
    EXPECT_TRUE(settings.automatic_address);
    EXPECT_TRUE(settings.automatic_dns);
}

TEST_F(NetBlock, ReadsWhatItWrote)
{
    WriteNetSettings(fixed_settings(), block);
    EXPECT_TRUE(ReadNetSettings(block) == fixed_settings());
}

TEST_F(NetBlock, WritesBothVersions)
{
    WriteNetSettings(fixed_settings(), block);
    const unsigned char address[] = {192, 168, 0, 50};
    EXPECT_EQ(0, memcmp(block + 0x14, address, 4));
    EXPECT_EQ(0, memcmp(block + 0x48, address, 4));
    EXPECT_EQ(12, block[0x40]);
}

TEST_F(NetBlock, KeepsWhatTheDashboardDoesntSet)
{
    block[0x40] = 3;
    memcpy(block + 0x5C, "myxbox", 6);
    WriteNetSettings(fixed_settings(), block);
    EXPECT_EQ(3 + 12, block[0x40]);
    EXPECT_EQ(0, memcmp(block + 0x5C, "myxbox", 6));
}

TEST_F(NetBlock, AutomaticAgainLeavesNoFixedAddressForOldGames)
{
    NetSettings settings = fixed_settings();
    WriteNetSettings(settings, block);
    settings.automatic_address = true;
    WriteNetSettings(settings, block);
    EXPECT_EQ(0, block[0x14]);
    EXPECT_EQ(8, block[0x40]);
}

TEST_F(NetBlock, TheLeaseFillsOnlyWhatIsAutomatic)
{
    NetSettings settings = fixed_settings();
    settings.automatic_address = true;
    PutAddress(0x160, 192, 168, 1, 7);
    PutAddress(0x17C, 1, 1, 1, 1);
    const NetSettings filled = FillFromLease(settings, block);
    EXPECT_EQ("192.168.1.7", FormatIpAddress(filled.address));
    EXPECT_EQ("8.8.8.8", FormatIpAddress(filled.first_dns));
}

TEST(IpAddresses, AreParsedOnlyIfComplete)
{
    IpAddress address = 7;
    EXPECT_TRUE(ParseIpAddress(" 192.168.0.1 ", address));
    EXPECT_EQ(0xC0A80001u, address);
    const char *const wrong[] = {"", "1.2.3", "1.2.3.4.5", "1.2.3.256", "1.2.3.x", "1..2.3", "1.2.3.4.", "-1.2.3.4"};
    for (size_t i = 0; i < sizeof(wrong) / sizeof(wrong[0]); i++)
    {
        EXPECT_FALSE(ParseIpAddress(wrong[i], address)) << wrong[i];
    }
    EXPECT_EQ(0xC0A80001u, address);
}

TEST(NetProblems, GoodSettingsHaveNone)
{
    EXPECT_EQ("", FindNetProblem(fixed_settings()));
    const NetSettings automatic = {true, 0, 0, 0, true, 0, 0};
    EXPECT_EQ("", FindNetProblem(automatic));
}

TEST(NetProblems, WrongAddressesAreFound)
{
    const IpAddress wrong[] = {0, 0x7F000001, 0xE0000001, 0xC0A80000, 0xC0A800FF, 0xC0A80001};
    for (size_t i = 0; i < sizeof(wrong) / sizeof(wrong[0]); i++)
    {
        NetSettings settings = fixed_settings();
        settings.address = wrong[i];
        EXPECT_NE("", FindNetProblem(settings)) << FormatIpAddress(wrong[i]);
    }
}

TEST(NetProblems, WrongMasksGatewaysAndDnsServersAreFound)
{
    NetSettings mask = fixed_settings();
    mask.mask = 0xFF00FF00;
    EXPECT_NE("", FindNetProblem(mask));
    NetSettings gateway = fixed_settings();
    gateway.gateway = 0xC0A80101;
    EXPECT_NE("", FindNetProblem(gateway));
    NetSettings dns = fixed_settings();
    dns.first_dns = 0;
    EXPECT_NE("", FindNetProblem(dns));
}

TEST(VideoStandards, GamesOfTheConsolesRegionChangeNothing)
{
    EXPECT_EQ(STANDARD_PAL, StandardForGame(STANDARD_PAL, 4));
    EXPECT_EQ(STANDARD_PAL, StandardForGame(STANDARD_PAL, 7));
    EXPECT_EQ(STANDARD_NTSC_J, StandardForGame(STANDARD_NTSC_J, 3));
}

TEST(VideoStandards, OtherGamesGetTheirOwn)
{
    EXPECT_EQ(STANDARD_NTSC_M, StandardForGame(STANDARD_PAL, 1));
    EXPECT_EQ(STANDARD_NTSC_M, StandardForGame(STANDARD_PAL, 3));
    EXPECT_EQ(STANDARD_NTSC_J, StandardForGame(STANDARD_PAL, 2));
    EXPECT_EQ(STANDARD_PAL, StandardForGame(STANDARD_NTSC_M, 4));
}

TEST(VideoStandards, WithoutARegionNothingChanges)
{
    EXPECT_EQ(STANDARD_NTSC_M, StandardForGame(STANDARD_NTSC_M, 0));
    EXPECT_EQ(STANDARD_NTSC_M, StandardForGame(STANDARD_NTSC_M, 0x80000000));
    EXPECT_EQ(STANDARD_UNKNOWN, StandardForGame(STANDARD_UNKNOWN, 1));
}

TEST(OldVideo, SurvivesItsFile)
{
    const OldVideoSettings old = {OldVideoSettings::GAME, STANDARD_PAL, 0x4B};
    OldVideoSettings read;
    ASSERT_TRUE(ParseOldVideo(FormatOldVideo(old), read));
    EXPECT_EQ(OldVideoSettings::GAME, read.reason);
    EXPECT_EQ(STANDARD_PAL, read.standard);
    EXPECT_EQ(0x4Bu, read.flags);
    EXPECT_FALSE(ParseOldVideo("", read));
    EXPECT_FALSE(ParseOldVideo("{\"standard\": 9, \"flags\": 0}", read));
}

TEST(OldVideo, OnlyATrialCanHaveAnUnknownStandard)
{
    const OldVideoSettings trial = {OldVideoSettings::TRIAL, STANDARD_UNKNOWN, 0x4B};
    const OldVideoSettings game = {OldVideoSettings::GAME, STANDARD_UNKNOWN, 0x4B};
    OldVideoSettings read;
    EXPECT_TRUE(ParseOldVideo(FormatOldVideo(trial), read));
    EXPECT_FALSE(ParseOldVideo(FormatOldVideo(game), read));
}

TEST(FactorySettings, TheChecksumFollowsTheStandard)
{
    unsigned char section[FACTORY_SECTION_SIZE];
    memset(section, 0xF0, sizeof(section));
    EXPECT_FALSE(IsFactorySectionValid(section));
    SetFactoryVideo(section, 0x00800300);
    EXPECT_TRUE(IsFactorySectionValid(section));
    EXPECT_EQ(0x03, section[0x29]);
    EXPECT_EQ(0x80, section[0x2A]);
    EXPECT_EQ(0xF0, section[0x2C]);
}

TEST(FactorySettings, TheChecksumIsTheConsoles)
{
    unsigned char section[FACTORY_SECTION_SIZE] = {0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01};
    EXPECT_TRUE(IsFactorySectionValid(section)); // FFFFFFFF + 1 carries: 1, inverted
    section[9] = 1;
    EXPECT_FALSE(IsFactorySectionValid(section));
}

TEST(FactorySettings, AnotherStandardIsStillTheSameConsole)
{
    unsigned char section[FACTORY_SECTION_SIZE] = {0, 0, 0, 0, '1', '2', '3'};
    unsigned char other[FACTORY_SECTION_SIZE];
    memcpy(other, section, sizeof(other));
    SetFactoryVideo(other, 0x00800300);
    EXPECT_TRUE(IsSameConsole(section, other));
    other[5] = '9';
    EXPECT_FALSE(IsSameConsole(section, other));
}

TEST(VideoMode, HasUnleashXsNames)
{
    TvMode mode;
    ASSERT_TRUE(ParseTvMode("ntsc j", "", mode));
    EXPECT_EQ(STANDARD_NTSC_J, mode.standard);
    ASSERT_TRUE(ParseTvMode("PAL60", "", mode));
    EXPECT_TRUE(mode.standard == STANDARD_PAL && mode.is_60hz);
    ASSERT_TRUE(ParseTvMode("PAL", "60", mode));
    EXPECT_TRUE(mode.is_60hz);
    ASSERT_TRUE(ParseTvMode("PAL50", "60", mode));
    EXPECT_FALSE(mode.is_60hz);
    EXPECT_FALSE(ParseTvMode("SECAM", "", mode));
}
