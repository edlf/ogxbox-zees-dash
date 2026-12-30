#include "screen_map.h"
#include <gtest/gtest.h>

static const int WIDTH = 640;
static const int HEIGHT = 480;

TEST(ScreenMap, ChangesNothingAtFullSize)
{
    const ScreenMap map(FULL_SCREEN, WIDTH, HEIGHT);
    EXPECT_TRUE(map.IsFullSize());
    EXPECT_EQ(123.0f, map.X(123.0f));
    EXPECT_EQ(45.25f, map.EdgeY(45.25f));
}

TEST(ScreenMap, MovesAFullSizePictureByWholePixels)
{
    const ScreenPlacement moved = {-12, 7, SCREEN_SIZE_FULL, SCREEN_SIZE_FULL};
    const ScreenMap map(moved, WIDTH, HEIGHT);
    EXPECT_EQ(88.0f, map.X(100.0f));
    EXPECT_EQ(107.0f, map.Y(100.0f));
}

TEST(ScreenMap, ShrinksTowardsTheMiddle)
{
    const ScreenPlacement smaller = {0, 0, 90, 80};
    const ScreenMap map(smaller, WIDTH, HEIGHT);
    EXPECT_NEAR(32.0f, map.X(0.0f), 0.01f);
    EXPECT_NEAR(608.0f, map.X((float)WIDTH), 0.01f);
    EXPECT_NEAR(48.0f, map.Y(0.0f), 0.01f);
    EXPECT_NEAR(240.0f, map.Y(HEIGHT / 2.0f), 0.01f);
}

TEST(ScreenMap, MovesASmallerPicture)
{
    const ScreenPlacement placement = {10, -5, 90, 90};
    const ScreenMap map(placement, WIDTH, HEIGHT);
    EXPECT_NEAR(42.0f, map.X(0.0f), 0.01f);
    EXPECT_NEAR(19.0f, map.Y(0.0f), 0.01f);
}

TEST(ScreenMap, PutsEdgesOnWholePixelsInASmallerPicture)
{
    const ScreenPlacement smaller = {0, 0, 95, 95};
    const ScreenMap map(smaller, WIDTH, HEIGHT);
    EXPECT_EQ(26.0f, map.EdgeX(10.6f));
    EXPECT_EQ(26.0f, map.EdgeX(10.4f));
}

TEST(ScreenPlacement, StaysWithinItsLimits)
{
    const ScreenPlacement wild = {-1000, 1000, 10, 200};
    const ScreenPlacement expected = {-SCREEN_OFFSET_MAX, SCREEN_OFFSET_MAX, SCREEN_SIZE_MIN, SCREEN_SIZE_FULL};
    EXPECT_TRUE(ClampPlacement(wild) == expected);
}
