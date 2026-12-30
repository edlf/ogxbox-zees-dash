#include "disc_settings.h"
#include "parse_error.h"
#include <gtest/gtest.h>

static JsonValue parse(const char *text)
{
    JsonValue document;
    ParseError error;
    EXPECT_TRUE(ParseJson(text, document, error)) << error.message;
    return document;
}

TEST(DiscPreferences, StartNothingWithoutSettings)
{
    const DiscPreferences preferences = ReadDiscPreferences(JsonValue::Object());
    for (int i = 0; i < DISC_KIND_COUNT; i++)
    {
        EXPECT_FALSE(preferences.kinds[i].auto_start);
    }
}

TEST(DiscPreferences, AreReadAsTheyWereWritten)
{
    DiscPreferences preferences = ReadDiscPreferences(JsonValue::Object());
    preferences.kinds[DISC_AUDIO].auto_start = true;
    preferences.kinds[DISC_DATA].program = "E:\\Apps\\XBMC\\default.xbe";
    JsonValue document = JsonValue::Object();
    WriteDiscPreferences(preferences, document);
    EXPECT_TRUE(preferences == ReadDiscPreferences(document));
}

TEST(DiscPreferences, UnderstandTheOldSettings)
{
    const DiscPreferences preferences = ReadDiscPreferences(parse(R"({"autoOpenDiscs": true, "dvdPlayer": "E:/DVD/default.xbe"})"));
    EXPECT_FALSE(preferences.kinds[DISC_GAME].auto_start);
    EXPECT_TRUE(preferences.kinds[DISC_VIDEO].auto_start);
    EXPECT_EQ("E:\\DVD\\default.xbe", preferences.kinds[DISC_VIDEO].program);
}

TEST(DiscPreferences, ReplaceTheOldSettings)
{
    JsonValue document = parse(R"({"autoLaunchGames": true})");
    WriteDiscPreferences(ReadDiscPreferences(document), document);
    EXPECT_FALSE(document.Has("autoLaunchGames"));
    EXPECT_TRUE(ReadDiscPreferences(document).kinds[DISC_GAME].auto_start);
}
