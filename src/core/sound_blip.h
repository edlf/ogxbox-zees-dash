#ifndef SOUND_BLIP_H_
#define SOUND_BLIP_H_

// The short tones the menus play, made instead of read from files. No XDK headers.

#include <vector>

struct BlipShape
{
    double first_hertz; // It glides from this
    double last_hertz;  // to this
    int milliseconds;
    double loudness; // 0 to 1
};

// One channel, fading out so it ends without a click
std::vector<short> MakeBlip(const BlipShape &shape, int samples_per_second);

#endif // SOUND_BLIP_H_
