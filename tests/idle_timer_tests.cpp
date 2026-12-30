#include "idle_timer.h"
#include <gtest/gtest.h>

static const uint32_t START = 5000;
static const uint32_t SECOND = 1000;
static const uint32_t MINUTE = 60 * SECOND;

class IdleFor10Minutes : public testing::Test
{
  protected:
    void SetUp() override
    {
        m_idle.SetLimit(10);
        m_idle.Use(START);
    }

    IdleTimer m_idle;
};

TEST_F(IdleFor10Minutes, SaysNothingBeforeTheLastMinute)
{
    EXPECT_FALSE(m_idle.IsEnding(START + 9 * MINUTE - 1));
}

TEST_F(IdleFor10Minutes, WarnsForTheLastMinute)
{
    EXPECT_TRUE(m_idle.IsEnding(START + 9 * MINUTE));
    EXPECT_EQ(60, m_idle.SecondsLeft(START + 9 * MINUTE));
}

TEST_F(IdleFor10Minutes, CountsAStartedSecondAsWhole)
{
    EXPECT_EQ(1, m_idle.SecondsLeft(START + 10 * MINUTE - 1));
}

TEST_F(IdleFor10Minutes, IsOverAfterThem)
{
    EXPECT_EQ(0, m_idle.SecondsLeft(START + 10 * MINUTE));
    EXPECT_EQ(0, m_idle.SecondsLeft(START + 20 * MINUTE));
}

TEST_F(IdleFor10Minutes, StartsAgainWhenItIsUsed)
{
    m_idle.Use(START + 9 * MINUTE + 30 * SECOND);
    EXPECT_FALSE(m_idle.IsEnding(START + 10 * MINUTE));
}

TEST_F(IdleFor10Minutes, KeepsTheLatestUse)
{
    m_idle.Use(START + 5 * MINUTE);
    m_idle.Use(START);
    EXPECT_FALSE(m_idle.IsEnding(START + 10 * MINUTE));
}

TEST(IdleTimer, NeverEndsWithoutALimit)
{
    IdleTimer idle;
    idle.Use(START);
    EXPECT_FALSE(idle.IsEnding(START + 1000 * MINUTE));
}

TEST(IdleTimer, WarnsForHalfOfASingleMinute)
{
    IdleTimer idle;
    idle.SetLimit(1);
    idle.Use(START);
    EXPECT_FALSE(idle.IsEnding(START + 29 * SECOND));
    EXPECT_TRUE(idle.IsEnding(START + 30 * SECOND));
}
