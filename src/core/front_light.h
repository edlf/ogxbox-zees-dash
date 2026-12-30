#ifndef FRONT_LIGHT_H_
#define FRONT_LIGHT_H_

#include "json_document.h"

// The light around the eject button
enum LedColor
{
    LED_AUTOMATIC,
    LED_GREEN,
    LED_ORANGE,
    LED_RED,
    LED_OFF,
    LED_COLOR_COUNT
};
// As in Config.json and the settings
const char *LedColorName(LedColor color);

// What can have its own color, the most important first
enum LightActivity
{
    LIGHT_COPYING,
    LIGHT_BUSY, // Other slow work
    LIGHT_FTP_RECEIVING,
    LIGHT_FTP_SENDING,
    LIGHT_SCREEN_SAVER,
    LIGHT_ACTIVITY_COUNT
};

struct LightSettings
{
    LedColor normal;
    LedColor activities[LIGHT_ACTIVITY_COUNT]; // LED_AUTOMATIC: the normal one
};

bool operator==(const LightSettings &a, const LightSettings &b);

LightSettings ReadLightSettings(const JsonValue &document);
void WriteLightSettings(const LightSettings &settings, JsonValue &document);

struct LightActivities
{
    bool is_active[LIGHT_ACTIVITY_COUNT];
};
LedColor ChooseLight(const LightSettings &settings, const LightActivities &activities);

#endif // FRONT_LIGHT_H_
