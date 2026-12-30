#include "console_labels.h"
#include "text_utils.h"
#include "translation.h"
#include <xtl.h>

std::string DescribeGameRegion(unsigned int region)
{
    switch (region)
    {
    case XC_GAME_REGION_NA:
        return Translated("North America");
    case XC_GAME_REGION_JAPAN:
        return Translated("Japan");
    case XC_GAME_REGION_RESTOFWORLD:
        return Translated("Europe, Australia and others");
    case XC_GAME_REGION_MANUFACTURING:
        return Translated("manufacturing");
    default:
        return Translated("unknown");
    }
}

std::string DescribeSpeakers(unsigned long audio_flags)
{
    const unsigned long speakers = XC_AUDIO_FLAGS_BASIC(audio_flags);
    return (speakers == XC_AUDIO_FLAGS_MONO) ? Translated("mono") : (speakers == XC_AUDIO_FLAGS_SURROUND) ? Translated("Dolby Surround") : Translated("stereo");
}

std::string DescribeGameRating(unsigned int rating)
{
    static const char *const names[] = {"all games", "Adults Only", "Mature", "Teen", "Everyone", "Kids to Adults", "Early Childhood"};
    if (rating == XC_PC_ESRB_ALL)
    {
        return names[rating];
    }
    return (rating <= XC_PC_ESRB_EARLY_CHILDHOOD) ? Say("up to %1", Translated(names[rating])) : Translated("unknown");
}

std::string DescribeMovieRating(unsigned int rating)
{
    static const char *const names[] = {"all movies", "NC-17", "R", "level 5", "PG-13", "PG", "level 2", "G"};
    if (rating == 0)
    {
        return Translated(names[rating]);
    }
    return (rating <= MOVIE_RATING_LOWEST) ? Say("up to %1", Translated(names[rating])) : Translated("unknown");
}

std::string DescribeDvdRegion(unsigned int region)
{
    return (region == 0) ? Translated("not set") : FormatText("%u", region);
}
