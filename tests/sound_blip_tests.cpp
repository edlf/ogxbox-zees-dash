#include "sound_blip.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <stdlib.h>

static const BlipShape TONE = {1000.0, 1000.0, 40, 0.5};

TEST(SoundBlip, LastsAsLongAsAsked)
{
    EXPECT_EQ(882u, MakeBlip(TONE, 22050).size());
}

TEST(SoundBlip, StartsAndEndsWithoutAClick)
{
    const std::vector<short> samples = MakeBlip(TONE, 22050);
    EXPECT_LT(abs(samples.front()), 100);
    EXPECT_LT(abs(samples.back()), 100);
}

TEST(SoundBlip, IsAsLoudAsAsked)
{
    const std::vector<short> samples = MakeBlip(TONE, 22050);
    const short loudest = *std::max_element(samples.begin(), samples.end());
    EXPECT_GT(loudest, 12000);
    EXPECT_LE(loudest, 16384);
}
