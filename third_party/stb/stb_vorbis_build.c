#define STB_VORBIS_BUILD
#include <math.h>

// The Xbox's pow() isn't exact: 50 to the power of 1 is less than 50. Then
// stb_vorbis, which only uses it for whole numbers, can't open some files.
static double whole_power(double base, int exponent)
{
    double power = 1.0;
    int i;
    for (i = 0; i < exponent; i++)
    {
        power *= base;
    }
    return power;
}
#define pow whole_power

#include "stb_vorbis_config.h"
