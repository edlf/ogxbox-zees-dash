#include "room_tally.h"
#include <gtest/gtest.h>

static const unsigned int CLUSTER = 16384;

static DriveRoom free_clusters(unsigned long long count)
{
    const DriveRoom room = {1000ull * CLUSTER, count * CLUSTER, CLUSTER, true};
    return room;
}

TEST(RoomTally, FitsWhenItTakesAllThatIsFree)
{
    RoomTally tally(free_clusters(2));

    tally.Add(2 * CLUSTER);

    EXPECT_TRUE(tally.Fits());
}

TEST(RoomTally, DoesNotFitWithOneByteTooMany)
{
    RoomTally tally(free_clusters(2));

    tally.Add(2 * CLUSTER + 1);

    EXPECT_FALSE(tally.Fits());
}

TEST(RoomTally, SmallFilesTakeAWholeClusterEach)
{
    RoomTally tally(free_clusters(2));

    tally.Add(1);
    tally.Add(1);
    tally.Add(1);

    EXPECT_FALSE(tally.Fits());
}

TEST(RoomTally, AnEmptyFileTakesNothing)
{
    RoomTally tally(free_clusters(0));

    tally.Add(0);

    EXPECT_TRUE(tally.Fits());
}

TEST(RoomTally, AReplacedFileMakesRoom)
{
    RoomTally tally(free_clusters(1));

    tally.Add(3 * CLUSTER);
    tally.AddReplaced(CLUSTER + 1);

    EXPECT_TRUE(tally.Fits());
}

TEST(RoomTally, AReplacedFileThatIsTooSmallIsNotEnough)
{
    RoomTally tally(free_clusters(1));

    tally.Add(3 * CLUSTER);
    tally.AddReplaced(CLUSTER);

    EXPECT_FALSE(tally.Fits());
}

TEST(RoomTally, NeededIsLessWhatIsReplaced)
{
    RoomTally tally(free_clusters(0));

    tally.Add(3 * CLUSTER);
    tally.AddReplaced(CLUSTER);

    EXPECT_EQ(2ull * CLUSTER, tally.Needed());
}

TEST(RoomTally, NothingIsNeededForSmallerFilesThanTheOldOnes)
{
    RoomTally tally(free_clusters(0));

    tally.Add(CLUSTER);
    tally.AddReplaced(3 * CLUSTER);

    EXPECT_EQ(0ull, tally.Needed());
}

TEST(RoomTally, FitsWhenTheFreeRoomIsNotKnown)
{
    const DriveRoom unknown = {0, 0, 0, false};
    RoomTally tally(unknown);

    tally.Add(1);

    EXPECT_TRUE(tally.Fits());
}

TEST(RoomTally, AddsUpMoreThanFourGigabytes)
{
    const unsigned long long three_gigabytes = 3ull << 30;
    RoomTally tally(free_clusters((5ull << 30) / CLUSTER));

    tally.Add(three_gigabytes);
    tally.Add(three_gigabytes);

    EXPECT_FALSE(tally.Fits());
}
