#ifndef CLOCK_FIELDS_H_
#define CLOCK_FIELDS_H_

// A date and time being changed field by field. No XDK headers.

enum ClockField
{
    CLOCK_YEAR,
    CLOCK_MONTH,
    CLOCK_DAY,
    CLOCK_HOUR,
    CLOCK_MINUTE,
    CLOCK_FIELD_COUNT
};

struct ClockFields
{
    int values[CLOCK_FIELD_COUNT];
};

int DaysInMonth(int year, int month);
// One field up or down, around at its ends. The day stays in the month.
void StepClockField(ClockFields &clock, ClockField field, int step);

#endif // CLOCK_FIELDS_H_
