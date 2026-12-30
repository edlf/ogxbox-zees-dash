#include "transfer_pace.h"
#include <gtest/gtest.h>

static const unsigned long long MEGABYTE = 1024 * 1024;

static void copy_for(TransferPace &pace, uint32_t from, uint32_t to, unsigned long long bytes_each_100_ms)
{
    for (uint32_t now = from; now <= to; now += 100)
    {
        pace.Add(bytes_each_100_ms, now);
    }
}

TEST(TransferPace, IsNotKnownInTheFirstSecond)
{
    TransferPace pace;
    copy_for(pace, 0, 900, MEGABYTE);
    EXPECT_EQ(0u, pace.Speed());
}

TEST(TransferPace, IsTheBytesOfASecond)
{
    TransferPace pace;
    copy_for(pace, 7000, 9000, MEGABYTE);
    EXPECT_EQ(10 * MEGABYTE, pace.Speed());
}

TEST(TransferPace, ForgetsWhatIsLongAgo)
{
    TransferPace pace;
    copy_for(pace, 0, 10000, 10 * MEGABYTE);
    copy_for(pace, 10100, 20000, MEGABYTE);
    EXPECT_EQ(10 * MEGABYTE, pace.Speed());
}

TEST(TransferPace, ChangesTwiceASecond)
{
    TransferPace pace;
    EXPECT_TRUE(pace.Add(1, 1000));
    EXPECT_FALSE(pace.Add(1, 1499));
    EXPECT_TRUE(pace.Add(1, 1500));
}

TEST(DescribePace, HasTheSpeedAndTheTimeLeft)
{
    EXPECT_EQ("10.0 MB/s   1:05 left", DescribePace(10 * MEGABYTE, 650 * MEGABYTE));
}

TEST(DescribePace, RoundsTheTimeUp)
{
    EXPECT_EQ("10.0 MB/s   0:01 left", DescribePace(10 * MEGABYTE, 1));
}

TEST(DescribePace, IsEmptyWithoutASpeed)
{
    EXPECT_EQ("", DescribePace(0, MEGABYTE));
}

TEST(DescribePace, ShowsNoMoreThanAHundredHours)
{
    EXPECT_EQ("1 B/s   99:59:59 left", DescribePace(1, 1000 * MEGABYTE * MEGABYTE));
}
