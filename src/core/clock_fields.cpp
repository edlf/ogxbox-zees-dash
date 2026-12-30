#include "clock_fields.h"

static const int FIRST_YEAR = 2001;
static const int LAST_YEAR = 2099;

int DaysInMonth(int year, int month)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return (month == 2 && leap) ? 29 : days[month - 1];
}

static int step_around(int value, int step, int first, int last)
{
    const int moved = value + step;
    return (moved < first) ? last : (moved > last) ? first : moved;
}

void StepClockField(ClockFields &clock, ClockField field, int step)
{
    int *const values = clock.values;
    const int first[CLOCK_FIELD_COUNT] = {FIRST_YEAR, 1, 1, 0, 0};
    const int last[CLOCK_FIELD_COUNT] = {LAST_YEAR, 12, DaysInMonth(values[CLOCK_YEAR], values[CLOCK_MONTH]), 23, 59};
    values[field] = step_around(values[field], step, first[field], last[field]);

    const int days = DaysInMonth(values[CLOCK_YEAR], values[CLOCK_MONTH]);
    values[CLOCK_DAY] = (values[CLOCK_DAY] > days) ? days : values[CLOCK_DAY];
}
