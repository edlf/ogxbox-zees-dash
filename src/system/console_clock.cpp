#include "console_clock.h"
#include "kernel.h"
#include "stored_settings.h"
#include <string.h>

// The kernel's numbers for the console's settings
enum ConsoleSetting
{
    SETTING_BIAS = 0,
    SETTING_STANDARD_NAME = 1,
    SETTING_STANDARD_START = 2,
    SETTING_STANDARD_BIAS = 3,
    SETTING_DAYLIGHT_NAME = 4,
    SETTING_DAYLIGHT_START = 5,
    SETTING_DAYLIGHT_BIAS = 6
};

static const ULONG TYPE_BINARY = 3;
static const ULONG TYPE_NUMBER = 4;

// 0 if it can't be read. All of these are 4 bytes.
template <class T> static void read_setting(ConsoleSetting setting, T &value)
{
    ULONG type;
    ULONG size;
    if (ExQueryNonVolatileSetting(setting, &type, &value, sizeof(value), &size) < 0)
    {
        memset(&value, 0, sizeof(value));
    }
}

template <class T> static bool save_setting(ConsoleSetting setting, ULONG type, const T &value)
{
    return ExSaveNonVolatileSetting(setting, type, const_cast<T *>(&value), sizeof(value)) >= 0;
}

ZoneSettings ReadTimeZone()
{
    ZoneSettings zone;
    read_setting(SETTING_BIAS, zone.bias);
    read_setting(SETTING_STANDARD_NAME, zone.standard_name);
    read_setting(SETTING_STANDARD_START, zone.standard_start);
    read_setting(SETTING_STANDARD_BIAS, zone.standard_bias);
    read_setting(SETTING_DAYLIGHT_NAME, zone.daylight_name);
    read_setting(SETTING_DAYLIGHT_START, zone.daylight_start);
    read_setting(SETTING_DAYLIGHT_BIAS, zone.daylight_bias);
    return zone;
}

bool SaveTimeZone(const ZoneSettings &zone)
{
    return save_setting(SETTING_BIAS, TYPE_NUMBER, zone.bias) && save_setting(SETTING_STANDARD_NAME, TYPE_BINARY, zone.standard_name) &&
           save_setting(SETTING_STANDARD_START, TYPE_BINARY, zone.standard_start) && save_setting(SETTING_STANDARD_BIAS, TYPE_NUMBER, zone.standard_bias) &&
           save_setting(SETTING_DAYLIGHT_NAME, TYPE_BINARY, zone.daylight_name) && save_setting(SETTING_DAYLIGHT_START, TYPE_BINARY, zone.daylight_start) &&
           save_setting(SETTING_DAYLIGHT_BIAS, TYPE_NUMBER, zone.daylight_bias);
}

bool IsDaylightTimeOn()
{
    return (ReadStoredNumber(STORED_FLAGS) & FLAG_NO_DAYLIGHT_TIME) == 0;
}

bool SaveDaylightTime(bool on)
{
    const unsigned int flags = ReadStoredNumber(STORED_FLAGS);
    return SaveStoredNumber(STORED_FLAGS, on ? flags & ~FLAG_NO_DAYLIGHT_TIME : flags | FLAG_NO_DAYLIGHT_TIME);
}

ClockFields ReadLocalClock()
{
    SYSTEMTIME now;
    GetLocalTime(&now);
    const ClockFields clock = {{now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute}};
    return clock;
}

bool SetUtcClock(unsigned long long time)
{
    LARGE_INTEGER system_time;
    system_time.QuadPart = (LONGLONG)time;
    return NtSetSystemTime(&system_time, NULL) >= 0;
}

static LONGLONG to_ticks(const ClockFields &clock)
{
    SYSTEMTIME parts;
    memset(&parts, 0, sizeof(parts));
    parts.wYear = (WORD)clock.values[CLOCK_YEAR];
    parts.wMonth = (WORD)clock.values[CLOCK_MONTH];
    parts.wDay = (WORD)clock.values[CLOCK_DAY];
    parts.wHour = (WORD)clock.values[CLOCK_HOUR];
    parts.wMinute = (WORD)clock.values[CLOCK_MINUTE];
    ULARGE_INTEGER time;
    SystemTimeToFileTime(&parts, (FILETIME *)&time);
    return (LONGLONG)time.QuadPart;
}

bool SetLocalClock(const ClockFields &clock)
{
    // The difference to UTC depends on the date, so it's only known once the
    // clock is there
    const LONGLONG wanted = to_ticks(clock);
    if (!SetUtcClock((unsigned long long)wanted))
    {
        return false;
    }
    const LONGLONG difference = to_ticks(ReadLocalClock()) - wanted;
    if (!SetUtcClock((unsigned long long)(wanted - difference)))
    {
        return false;
    }
    // Close to a change of time, that step can go over it
    const LONGLONG rest = to_ticks(ReadLocalClock()) - wanted;
    return rest == 0 || SetUtcClock((unsigned long long)(wanted - difference - rest));
}
