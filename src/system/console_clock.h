#ifndef CONSOLE_CLOCK_H_
#define CONSOLE_CLOCK_H_

// The console's clock, which runs in UTC, and its time zone. The zone is one of
// the console's own settings: games and the Xbox dashboard use it too.

#include "clock_fields.h"
#include "time_zones.h"

ClockFields ReadLocalClock();
// Seconds start at 0
bool SetLocalClock(const ClockFields &clock);
// In a FILETIME's units
bool SetUtcClock(unsigned long long time);

ZoneSettings ReadTimeZone();
bool SaveTimeZone(const ZoneSettings &zone);
// Off, the zone's standard time is used all year
bool IsDaylightTimeOn();
bool SaveDaylightTime(bool on);

#endif // CONSOLE_CLOCK_H_
