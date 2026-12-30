#include "front_light.h"
#include "config_text.h"
#include "name_choice.h"
#include <algorithm>

static const char *const g_ColorNames[LED_COLOR_COUNT] = {"automatic", "green", "orange", "red", "off"};
static const char *const g_ActivityKeys[LIGHT_ACTIVITY_COUNT] = {"copying", "busy", "ftpReceiving", "ftpSending", "screenSaver"};
static const char NORMAL_LIGHT[] = "normal";

const char *LedColorName(LedColor color)
{
    return g_ColorNames[color];
}

static LedColor parse_led_color(const std::string &name)
{
    return (LedColor)FindName(g_ColorNames, LED_COLOR_COUNT, name);
}

bool operator==(const LightSettings &a, const LightSettings &b)
{
    return a.normal == b.normal && std::equal(a.activities, a.activities + LIGHT_ACTIVITY_COUNT, b.activities);
}

LightSettings ReadLightSettings(const JsonValue &document)
{
    LightSettings settings;
    settings.normal = parse_led_color(ReadConfigText(document, "led"));
    const JsonValue &activities = document.Get("activityLed");
    for (int i = 0; i < LIGHT_ACTIVITY_COUNT; i++)
    {
        settings.activities[i] = parse_led_color(ReadConfigText(activities, g_ActivityKeys[i]));
    }
    return settings;
}

void WriteLightSettings(const LightSettings &settings, JsonValue &document)
{
    document.Set("led", MakeConfigText(LedColorName(settings.normal)));
    JsonValue &activities = document.ObjectAt("activityLed");
    for (int i = 0; i < LIGHT_ACTIVITY_COUNT; i++)
    {
        const LedColor color = settings.activities[i];
        activities.Set(g_ActivityKeys[i], MakeConfigText(color == LED_AUTOMATIC ? NORMAL_LIGHT : LedColorName(color)));
    }
}

LedColor ChooseLight(const LightSettings &settings, const LightActivities &activities)
{
    for (int i = 0; i < LIGHT_ACTIVITY_COUNT; i++)
    {
        if (activities.is_active[i] && settings.activities[i] != LED_AUTOMATIC)
        {
            return settings.activities[i];
        }
    }
    return settings.normal;
}
