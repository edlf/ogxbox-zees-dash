#include "saver_settings.h"
#include <gtest/gtest.h>

static SaverSettings make_saver(SaverKind kind)
{
    const SaverSettings settings = {60, kind, "Hello", "E:\\a.xmv", "E:\\Pictures", false};
    return settings;
}

TEST(SaverSettingsFile, AreReadAsTheyWereWritten)
{
    const SaverSettings settings = make_saver(SAVER_PICTURES);
    JsonValue document = JsonValue::Object();
    WriteSaverSettings(settings, document);
    EXPECT_TRUE(settings == ReadSaverSettings(document));
}

TEST(SaverSettingsFile, AreTheClockWithMusicWithoutTheObject)
{
    const SaverSettings settings = ReadSaverSettings(JsonValue::Object());
    EXPECT_EQ(SAVER_CLOCK, settings.kind);
    EXPECT_TRUE(settings.keeps_music);
}

TEST(UsableSavers, AreTheChosenOnes)
{
    EXPECT_EQ(SAVER_VIDEO, UsableSaver(make_saver(SAVER_VIDEO)));
}

TEST(UsableSavers, AreTheClockWithoutAVideo)
{
    SaverSettings settings = make_saver(SAVER_VIDEO);
    settings.video.erase();
    EXPECT_EQ(SAVER_CLOCK, UsableSaver(settings));
}
