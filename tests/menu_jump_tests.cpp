#include "menu_jump.h"
#include <gtest/gtest.h>

static const bool g_Enabled[] = {false, true, true, false, true, false};
static const int COUNT = 6;
static const MenuJump g_Jump(g_Enabled, COUNT);

TEST(MenuJumpTests, EndsAtTheTarget)
{
    EXPECT_EQ(4, g_Jump.From(1, 4));
}

TEST(MenuJumpTests, StopsBeforeADisabledTarget)
{
    EXPECT_EQ(2, g_Jump.From(1, 3));
}

TEST(MenuJumpTests, FindsTheFirstEnabledItem)
{
    EXPECT_EQ(1, g_Jump.From(4, 0));
}

TEST(MenuJumpTests, FindsTheLastEnabledItem)
{
    EXPECT_EQ(4, g_Jump.From(1, COUNT - 1));
}

TEST(MenuJumpTests, TakesATargetPastAnEndAsTheEnd)
{
    EXPECT_EQ(1, g_Jump.From(4, -4));
    EXPECT_EQ(4, g_Jump.From(1, 9));
}

TEST(MenuJumpTests, StaysWhereNothingElseIsEnabled)
{
    EXPECT_EQ(4, g_Jump.From(4, 5));
}
