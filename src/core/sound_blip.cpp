#include "sound_blip.h"
#include <math.h>

static const double PI = 3.14159265358979;
static const double LOUDEST = 32767.0;
static const int FADE_IN_MS = 2;

std::vector<short> MakeBlip(const BlipShape &shape, int samples_per_second)
{
    const int count = samples_per_second * shape.milliseconds / 1000;
    const int fade_in = samples_per_second * FADE_IN_MS / 1000;
    std::vector<short> samples(count);
    double angle = 0.0;
    for (int i = 0; i < count; i++)
    {
        const double part = (double)i / count;
        const double rise = (i < fade_in) ? (double)i / fade_in : 1.0;
        const double fall = (1.0 - part) * (1.0 - part);
        samples[i] = (short)(sin(angle) * rise * fall * shape.loudness * LOUDEST);
        angle += 2.0 * PI * (shape.first_hertz + (shape.last_hertz - shape.first_hertz) * part) / samples_per_second;
    }
    return samples;
}
