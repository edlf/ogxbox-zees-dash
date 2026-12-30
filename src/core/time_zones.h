#ifndef TIME_ZONES_H_
#define TIME_ZONES_H_

// Time zones as the console's own settings keep them. No XDK headers.

#include <string>

// "The last Sunday of October at 3": how the console stores a change of time
struct ZoneChange
{
    unsigned char month;   // 0: there is none
    unsigned char week;    // 5 is the last
    unsigned char weekday; // 0 is Sunday
    unsigned char hour;    // On the clock before the change
};

// Minutes are what is added to local time to get UTC, so east is negative
struct ZoneSettings
{
    int bias;
    char standard_name[4]; // "CET", or 4 letters without an end
    char daylight_name[4];
    ZoneChange standard_start;
    ZoneChange daylight_start;
    int standard_bias; // Added to bias
    int daylight_bias;
};

// West to east
int TimeZoneCount();
// "+01:00  Paris, Berlin, Madrid"
std::string TimeZoneLabel(int zone);
ZoneSettings TimeZoneSettings(int zone);
// The one with the same time all year, whatever its name. -1 if none has.
int FindTimeZone(const ZoneSettings &settings);
// Its label, or only "+01:00" if it isn't one of them
std::string DescribeTimeZone(const ZoneSettings &settings);

#endif // TIME_ZONES_H_
