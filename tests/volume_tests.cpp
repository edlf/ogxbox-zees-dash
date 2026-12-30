#include "volume.h"
#include <gtest/gtest.h>

TEST(Volume, FullIsUnchanged)
{
    EXPECT_EQ(0, VolumeLevel(100));
}

TEST(Volume, HalfIsSixDecibelsLess)
{
    EXPECT_NEAR(-602, VolumeLevel(50), 1);
}

TEST(Volume, NothingIsSilence)
{
    EXPECT_EQ(-10000, VolumeLevel(0));
}
