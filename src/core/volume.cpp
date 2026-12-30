#include "volume.h"
#include <math.h>

static const int SILENCE = -10000;
static const double HUNDREDTHS_PER_DECADE = 2000.0;

int VolumeLevel(int percent)
{
    if (percent <= 0)
    {
        return SILENCE;
    }
    return (percent >= 100) ? 0 : (int)(HUNDREDTHS_PER_DECADE * log10(percent / 100.0));
}
