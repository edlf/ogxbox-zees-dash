#include "front_light.h"
#include <gtest/gtest.h>

class FrontLight : public testing::Test
{
  protected:
    FrontLight() : m_settings(), m_activities()
    {
        m_settings.normal = LED_GREEN;
    }
    void Give(LightActivity activity, LedColor color)
    {
        m_settings.activities[activity] = color;
        m_activities.is_active[activity] = true;
    }
    LightSettings m_settings;
    LightActivities m_activities;
};

TEST_F(FrontLight, IsNormalWithoutAnActivity)
{
    m_settings.activities[LIGHT_COPYING] = LED_RED;
    EXPECT_EQ(LED_GREEN, ChooseLight(m_settings, m_activities));
}

TEST_F(FrontLight, HasTheActivitysColor)
{
    Give(LIGHT_FTP_SENDING, LED_ORANGE);
    EXPECT_EQ(LED_ORANGE, ChooseLight(m_settings, m_activities));
}

TEST_F(FrontLight, IsNormalForAnActivityWithoutAColor)
{
    Give(LIGHT_FTP_SENDING, LED_AUTOMATIC);
    EXPECT_EQ(LED_GREEN, ChooseLight(m_settings, m_activities));
}

TEST_F(FrontLight, HasTheMostImportantActivitysColor)
{
    Give(LIGHT_SCREEN_SAVER, LED_OFF);
    Give(LIGHT_COPYING, LED_RED);
    EXPECT_EQ(LED_RED, ChooseLight(m_settings, m_activities));
}

TEST_F(FrontLight, SettingsAreReadAsTheyWereWritten)
{
    Give(LIGHT_SCREEN_SAVER, LED_OFF);
    JsonValue document = JsonValue::Object();
    WriteLightSettings(m_settings, document);
    EXPECT_TRUE(m_settings == ReadLightSettings(document));
}
