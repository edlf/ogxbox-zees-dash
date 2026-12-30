#ifndef CONSOLE_LABELS_H_
#define CONSOLE_LABELS_H_

// The console's own settings in words

#include <string>

std::string DescribeGameRegion(unsigned int region);  // XC_GAME_REGION_NA and so on
std::string DescribeSpeakers(unsigned long audio_flags); // XC_AUDIO_FLAGS_MONO and so on
std::string DescribeGameRating(unsigned int rating);  // XC_PC_ESRB_ALL and so on
// 0 is every movie, then from the DVD level 7 (NC-17) down to MOVIE_RATING_LOWEST,
// which is 1 (G)
const unsigned int MOVIE_RATING_LOWEST = 7;
std::string DescribeMovieRating(unsigned int rating);
std::string DescribeDvdRegion(unsigned int region);   // 0 if none was set yet

#endif // CONSOLE_LABELS_H_
