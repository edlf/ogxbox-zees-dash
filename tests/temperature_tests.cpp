#include "temperature.h"
#include <gtest/gtest.h>

TEST(Temperature, IsShownInCelsius)
{
    EXPECT_EQ("45 C", DescribeTemperature(45, false));
}

TEST(Temperature, IsShownInFahrenheit)
{
    EXPECT_EQ("113 F", DescribeTemperature(45, true));
    EXPECT_EQ("115 F", DescribeTemperature(46, true));
}
