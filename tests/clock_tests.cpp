#include "clock_fields.h"
#include "ntp_packet.h"
#include "time_zones.h"
#include <gtest/gtest.h>
#include <string.h>

TEST(TimeZones, EachIsFoundByItsOwnSettings)
{
    for (int i = 0; i < TimeZoneCount(); i++)
    {
        EXPECT_EQ(i, FindTimeZone(TimeZoneSettings(i))) << TimeZoneLabel(i);
    }
}

TEST(TimeZones, EuropeChangesAtTheSameMoment)
{
    ZoneSettings london = TimeZoneSettings(0);
    // As the Xbox dashboard stores London
    const ZoneChange october = {10, 5, 0, 2};
    const ZoneChange march = {3, 5, 0, 1};
    london.bias = 0;
    london.standard_start = october;
    london.daylight_start = march;
    london.daylight_bias = -60;
    EXPECT_EQ("+00:00  London, Lisbon, Dublin", DescribeTimeZone(london));

    const ZoneSettings paris = TimeZoneSettings(FindTimeZone(london) + 2);
    EXPECT_EQ(-60, paris.bias);
    EXPECT_EQ(2, paris.daylight_start.hour);
    EXPECT_EQ(3, paris.standard_start.hour);
    EXPECT_EQ(0, memcmp("CEST", paris.daylight_name, 4));
}

TEST(TimeZones, OthersAreDescribedByTheirOffset)
{
    ZoneSettings settings;
    memset(&settings, 0, sizeof(settings));
    settings.bias = 210;
    EXPECT_EQ(-1, FindTimeZone(settings));
    EXPECT_EQ("-03:30", DescribeTimeZone(settings));
}

static ClockFields make_clock(int year, int month, int day, int hour, int minute)
{
    const ClockFields clock = {{year, month, day, hour, minute}};
    return clock;
}

TEST(ClockFields, GoAroundAtTheirEnds)
{
    ClockFields clock = make_clock(2099, 12, 31, 23, 0);
    StepClockField(clock, CLOCK_YEAR, 1);
    StepClockField(clock, CLOCK_DAY, 1);
    StepClockField(clock, CLOCK_HOUR, 1);
    StepClockField(clock, CLOCK_MINUTE, -1);
    EXPECT_EQ(2001, clock.values[CLOCK_YEAR]);
    EXPECT_EQ(1, clock.values[CLOCK_DAY]);
    EXPECT_EQ(0, clock.values[CLOCK_HOUR]);
    EXPECT_EQ(59, clock.values[CLOCK_MINUTE]);
}

TEST(ClockFields, TheDayStaysInTheMonth)
{
    ClockFields clock = make_clock(2028, 1, 31, 0, 0);
    StepClockField(clock, CLOCK_MONTH, 1);
    EXPECT_EQ(29, clock.values[CLOCK_DAY]);
    StepClockField(clock, CLOCK_YEAR, -1);
    EXPECT_EQ(28, clock.values[CLOCK_DAY]);
    StepClockField(clock, CLOCK_DAY, 1);
    EXPECT_EQ(1, clock.values[CLOCK_DAY]);
}

static const unsigned char COOKIE[NTP_COOKIE_SIZE] = {1, 2, 3, 4, 5, 6, 7, 8};

// A good answer: 2026-12-28 13:58:20.5 UTC
static void make_reply(unsigned char (&reply)[NTP_PACKET_SIZE])
{
    memset(reply, 0, sizeof(reply));
    reply[0] = (4 << 3) | 4;
    reply[1] = 2;
    memcpy(reply + 24, COOKIE, sizeof(COOKIE));
    const unsigned char sent[8] = {0xEE, 0xDC, 0xE9, 0x7C, 0x80, 0, 0, 0};
    memcpy(reply + 40, sent, sizeof(sent));
}

TEST(Ntp, AsksWithTheCookie)
{
    unsigned char request[NTP_PACKET_SIZE];
    MakeNtpRequest(COOKIE, request);
    EXPECT_EQ(0x23, request[0]);
    EXPECT_EQ(0, memcmp(request + 40, COOKIE, sizeof(COOKIE)));
}

TEST(Ntp, ReadsTheTime)
{
    unsigned char reply[NTP_PACKET_SIZE];
    make_reply(reply);
    unsigned long long time = 0;
    ASSERT_TRUE(ReadNtpReply(reply, sizeof(reply), COOKIE, time));
    // Unix time 1798466300.5
    EXPECT_EQ((1798466300ULL + 11644473600ULL) * 10000000ULL + 5000000ULL, time);

    // 2036-02-07 06:28:16 UTC is 0; a second later
    const unsigned char next_era[4] = {0, 0, 0, 1};
    memcpy(reply + 40, next_era, sizeof(next_era));
    ASSERT_TRUE(ReadNtpReply(reply, sizeof(reply), COOKIE, time));
    EXPECT_EQ((2085978497ULL + 11644473600ULL) * 10000000ULL + 5000000ULL, time);
}

TEST(Ntp, RefusesWhatIsNoGoodAnswer)
{
    unsigned char reply[NTP_PACKET_SIZE];
    unsigned long long time = 0;
    make_reply(reply);
    EXPECT_FALSE(ReadNtpReply(reply, NTP_PACKET_SIZE - 1, COOKIE, time));
    reply[24] ^= 1;
    EXPECT_FALSE(ReadNtpReply(reply, sizeof(reply), COOKIE, time)) << "another request's";
    make_reply(reply);
    reply[0] = (4 << 3) | 3;
    EXPECT_FALSE(ReadNtpReply(reply, sizeof(reply), COOKIE, time)) << "a request";
    make_reply(reply);
    reply[0] |= 0xC0;
    EXPECT_FALSE(ReadNtpReply(reply, sizeof(reply), COOKIE, time)) << "not synchronized";
    make_reply(reply);
    reply[1] = 0;
    EXPECT_FALSE(ReadNtpReply(reply, sizeof(reply), COOKIE, time)) << "refused";
    make_reply(reply);
    memset(reply + 40, 0, 8);
    EXPECT_FALSE(ReadNtpReply(reply, sizeof(reply), COOKIE, time)) << "no time";
}
