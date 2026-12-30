#include "remote_key.h"
#include <gtest/gtest.h>

TEST(RemoteKey, HasDigits)
{
    EXPECT_EQ('0', RemoteDigit(REMOTE_KEY_0));
    EXPECT_EQ('1', RemoteDigit(0xCE));
    EXPECT_EQ('9', RemoteDigit(REMOTE_KEY_9));
    EXPECT_EQ(0, RemoteDigit(REMOTE_KEY_SELECT));
}

TEST(RemoteKey, IsHeldWhileItRepeats)
{
    RemoteKeyHold hold;
    hold.Report(REMOTE_KEY_UP, 1000);
    hold.Report(REMOTE_KEY_UP, 1065);
    EXPECT_EQ(REMOTE_KEY_UP, hold.Held(1200));
}

TEST(RemoteKey, IsReleasedWhenNothingArrives)
{
    RemoteKeyHold hold;
    hold.Report(REMOTE_KEY_UP, 1000);
    EXPECT_EQ(REMOTE_KEY_NONE, hold.Held(1150));
}

TEST(RemoteKey, IsNotHeldBeforeTheFirst)
{
    EXPECT_EQ(REMOTE_KEY_NONE, RemoteKeyHold().Held(10));
}
