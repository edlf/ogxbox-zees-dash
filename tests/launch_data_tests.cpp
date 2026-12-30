#include "launch_data.h"
#include <gtest/gtest.h>

TEST(LaunchData, HasTheArgumentAfterTheMagic)
{
    const std::string data = MakeLaunchData("E:\\Roms\\a.zip");
    EXPECT_EQ("\x77\x67\x45\xEE"
              "E:\\Roms\\a.zip",
              std::string(data.c_str()));
}

TEST(LaunchData, SaysItIsAFile)
{
    EXPECT_EQ(1, MakeLaunchData("a")[0x2F4]);
}

TEST(LaunchData, IsAlwaysAsLongAsTheConsoleNeeds)
{
    EXPECT_EQ(LAUNCH_DATA_SIZE, MakeLaunchData(std::string(5000, 'a')).size());
}

TEST(LaunchData, CutsTheArgumentWhereItsSpaceEnds)
{
    EXPECT_EQ(4 + LAUNCH_ARGUMENT_MAX, std::string(MakeLaunchData(std::string(5000, 'a')).c_str()).size());
}
