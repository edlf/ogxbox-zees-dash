#include "time_zones.h"
#include "text_utils.h"
#include <string.h>

enum DaylightRule
{
    NO_DAYLIGHT_TIME,
    DAYLIGHT_EUROPE,
    DAYLIGHT_AMERICA,
    DAYLIGHT_AUSTRALIA,
    DAYLIGHT_NEW_ZEALAND
};

struct ZoneEntry
{
    int minutes_east;
    DaylightRule rule;
    const char *standard_name;
    const char *daylight_name;
    const char *places;
};

// Every entry has a different time or rule, so FindTimeZone() has one answer
static const ZoneEntry g_Zones[] = {
    {-660, NO_DAYLIGHT_TIME, "SST", "SST", "Pago Pago, Midway"},
    {-600, NO_DAYLIGHT_TIME, "HST", "HST", "Honolulu"},
    {-540, DAYLIGHT_AMERICA, "YST", "YDT", "Anchorage"},
    {-480, DAYLIGHT_AMERICA, "PST", "PDT", "Los Angeles, Vancouver"},
    {-420, DAYLIGHT_AMERICA, "MST", "MDT", "Denver, Edmonton"},
    {-420, NO_DAYLIGHT_TIME, "MST", "MST", "Phoenix"},
    {-360, DAYLIGHT_AMERICA, "CST", "CDT", "Chicago, Winnipeg"},
    {-360, NO_DAYLIGHT_TIME, "CST", "CST", "Mexico City, San Jose"},
    {-300, DAYLIGHT_AMERICA, "EST", "EDT", "New York, Toronto"},
    {-300, NO_DAYLIGHT_TIME, "EST", "EST", "Bogota, Lima, Panama"},
    {-240, DAYLIGHT_AMERICA, "AST", "ADT", "Halifax, Bermuda"},
    {-240, NO_DAYLIGHT_TIME, "AST", "AST", "Caracas, San Juan"},
    {-210, DAYLIGHT_AMERICA, "NST", "NDT", "St. John's"},
    {-180, NO_DAYLIGHT_TIME, "BRT", "BRT", "Sao Paulo, Buenos Aires"},
    {-60, DAYLIGHT_EUROPE, "AZT", "AZST", "Azores"},
    {-60, NO_DAYLIGHT_TIME, "CVT", "CVT", "Cape Verde"},
    {0, DAYLIGHT_EUROPE, "GMT", "BST", "London, Lisbon, Dublin"},
    {0, NO_DAYLIGHT_TIME, "GMT", "GMT", "Reykjavik, Accra"},
    {60, DAYLIGHT_EUROPE, "CET", "CEST", "Paris, Berlin, Madrid"},
    {60, NO_DAYLIGHT_TIME, "WAT", "WAT", "Lagos, Luanda, Tunis"},
    {120, DAYLIGHT_EUROPE, "EET", "EEST", "Athens, Helsinki, Kyiv"},
    {120, NO_DAYLIGHT_TIME, "SAST", "SAST", "Johannesburg, Maputo"},
    {180, NO_DAYLIGHT_TIME, "MSK", "MSK", "Moscow, Istanbul"},
    {210, NO_DAYLIGHT_TIME, "IRST", "IRST", "Tehran"},
    {240, NO_DAYLIGHT_TIME, "GST", "GST", "Dubai, Baku"},
    {270, NO_DAYLIGHT_TIME, "AFT", "AFT", "Kabul"},
    {300, NO_DAYLIGHT_TIME, "PKT", "PKT", "Karachi, Tashkent"},
    {330, NO_DAYLIGHT_TIME, "IST", "IST", "Mumbai, Delhi, Colombo"},
    {345, NO_DAYLIGHT_TIME, "NPT", "NPT", "Kathmandu"},
    {360, NO_DAYLIGHT_TIME, "BDT", "BDT", "Dhaka"},
    {390, NO_DAYLIGHT_TIME, "MMT", "MMT", "Yangon"},
    {420, NO_DAYLIGHT_TIME, "ICT", "ICT", "Bangkok, Jakarta, Hanoi"},
    {480, NO_DAYLIGHT_TIME, "CST", "CST", "Beijing, Singapore"},
    {540, NO_DAYLIGHT_TIME, "JST", "JST", "Tokyo, Seoul"},
    {570, DAYLIGHT_AUSTRALIA, "ACST", "ACDT", "Adelaide"},
    {570, NO_DAYLIGHT_TIME, "ACST", "ACST", "Darwin"},
    {600, DAYLIGHT_AUSTRALIA, "AEST", "AEDT", "Sydney, Melbourne"},
    {600, NO_DAYLIGHT_TIME, "AEST", "AEST", "Brisbane, Port Moresby"},
    {660, NO_DAYLIGHT_TIME, "NCT", "NCT", "Noumea, Honiara"},
    {720, DAYLIGHT_NEW_ZEALAND, "NZST", "NZDT", "Auckland, Wellington"},
    {720, NO_DAYLIGHT_TIME, "FJT", "FJT", "Fiji"},
    {780, NO_DAYLIGHT_TIME, "TOT", "TOT", "Tonga, Samoa"},
};

static ZoneChange make_change(int month, int week, int hour)
{
    const ZoneChange change = {(unsigned char)month, (unsigned char)week, 0, (unsigned char)hour};
    return change;
}

static void set_changes(const ZoneEntry &entry, ZoneSettings &settings)
{
    // All of Europe changes at the same moment, 1:00 UTC
    const int europe_hour = 1 + entry.minutes_east / 60;
    switch (entry.rule)
    {
    case DAYLIGHT_EUROPE:
        settings.daylight_start = make_change(3, 5, europe_hour);
        settings.standard_start = make_change(10, 5, europe_hour + 1);
        break;
    case DAYLIGHT_AMERICA:
        settings.daylight_start = make_change(3, 2, 2);
        settings.standard_start = make_change(11, 1, 2);
        break;
    case DAYLIGHT_AUSTRALIA:
        settings.daylight_start = make_change(10, 1, 2);
        settings.standard_start = make_change(4, 1, 3);
        break;
    case DAYLIGHT_NEW_ZEALAND:
        settings.daylight_start = make_change(9, 5, 2);
        settings.standard_start = make_change(4, 1, 3);
        break;
    default:
        return;
    }
    settings.daylight_bias = -60;
}

// Up to 4 letters; the rest stays 0
static void copy_name(const char *name, char (&target)[4])
{
    memcpy(target, name, (strlen(name) < sizeof(target)) ? strlen(name) : sizeof(target));
}

static std::string describe_offset(int minutes_east)
{
    const int minutes = (minutes_east < 0) ? -minutes_east : minutes_east;
    return FormatText("%c%02d:%02d", (minutes_east < 0) ? '-' : '+', minutes / 60, minutes % 60);
}

int TimeZoneCount()
{
    return sizeof(g_Zones) / sizeof(g_Zones[0]);
}

std::string TimeZoneLabel(int zone)
{
    return describe_offset(g_Zones[zone].minutes_east) + "  " + g_Zones[zone].places;
}

ZoneSettings TimeZoneSettings(int zone)
{
    const ZoneEntry &entry = g_Zones[zone];
    ZoneSettings settings;
    memset(&settings, 0, sizeof(settings));
    settings.bias = -entry.minutes_east;
    copy_name(entry.standard_name, settings.standard_name);
    copy_name(entry.daylight_name, settings.daylight_name);
    set_changes(entry, settings);
    return settings;
}

static bool is_same_change(const ZoneChange &a, const ZoneChange &b)
{
    return a.month == b.month && a.week == b.week && a.weekday == b.weekday && a.hour == b.hour;
}

static bool has_daylight_time(const ZoneSettings &settings)
{
    return settings.daylight_start.month != 0 && settings.standard_start.month != 0;
}

static bool is_same_time(const ZoneSettings &a, const ZoneSettings &b)
{
    if (a.bias + a.standard_bias != b.bias + b.standard_bias || has_daylight_time(a) != has_daylight_time(b))
    {
        return false;
    }
    return !has_daylight_time(a) || (a.bias + a.daylight_bias == b.bias + b.daylight_bias && is_same_change(a.standard_start, b.standard_start) &&
                                     is_same_change(a.daylight_start, b.daylight_start));
}

int FindTimeZone(const ZoneSettings &settings)
{
    for (int i = 0; i < TimeZoneCount(); i++)
    {
        if (is_same_time(settings, TimeZoneSettings(i)))
        {
            return i;
        }
    }
    return -1;
}

std::string DescribeTimeZone(const ZoneSettings &settings)
{
    const int zone = FindTimeZone(settings);
    return (zone >= 0) ? TimeZoneLabel(zone) : describe_offset(-(settings.bias + settings.standard_bias));
}
