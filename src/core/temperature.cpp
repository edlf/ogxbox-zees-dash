#include "temperature.h"
#include "text_utils.h"

std::string DescribeTemperature(int celsius, bool in_fahrenheit)
{
    return in_fahrenheit ? FormatText("%d F", (celsius * 9 + 2) / 5 + 32) : FormatText("%d C", celsius);
}
