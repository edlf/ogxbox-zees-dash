#include "console_model.h"
#include <gtest/gtest.h>

TEST(ConsoleVersion, ComesFromTheSmc)
{
    EXPECT_EQ("1.0", DescribeConsoleVersion("P01", VIDEO_CHIP_CONEXANT));
    EXPECT_EQ("1.1", DescribeConsoleVersion("P05", VIDEO_CHIP_CONEXANT));
    EXPECT_EQ("1.6", DescribeConsoleVersion("P2L", VIDEO_CHIP_XCALIBUR));
}

TEST(ConsoleVersion, TheVideoChipTellsTheMiddleOnesApart)
{
    EXPECT_EQ("1.2 or 1.3", DescribeConsoleVersion("P11", VIDEO_CHIP_CONEXANT));
    EXPECT_EQ("1.4 or 1.5", DescribeConsoleVersion("P11", VIDEO_CHIP_FOCUS));
}

TEST(ConsoleVersion, CanStartInTheMiddle)
{
    EXPECT_EQ("1.6", DescribeConsoleVersion("LP2", VIDEO_CHIP_XCALIBUR));
    EXPECT_EQ("1.4 or 1.5", DescribeConsoleVersion("1P1", VIDEO_CHIP_FOCUS));
}

TEST(ConsoleVersion, OthersAreUnknown)
{
    EXPECT_EQ("unknown", DescribeConsoleVersion("", VIDEO_CHIP_CONEXANT));
    EXPECT_EQ("unknown", DescribeConsoleVersion("X99", VIDEO_CHIP_CONEXANT));
}

TEST(Manufacture, IsInTheSerialNumber)
{
    EXPECT_EQ("week 9 of 2003, China", DescribeManufacture("116356230905"));
}

TEST(Manufacture, FactoriesItDoesntKnowHaveTheirNumber)
{
    EXPECT_EQ("week 41 of 2001, factory 09", DescribeManufacture("116356214109"));
}

TEST(Manufacture, IsEmptyForOtherSerials)
{
    EXPECT_EQ("", DescribeManufacture("000000000000"));
    EXPECT_EQ("", DescribeManufacture("11635623090"));
    EXPECT_EQ("", DescribeManufacture("11635623090X"));
}
