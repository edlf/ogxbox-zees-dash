#ifndef VIDEO_STANDARD_H_
#define VIDEO_STANDARD_H_

// The TV standard the console is set to, and the one a game is made for. No XDK
// headers.

#include <string>

enum VideoStandard
{
    STANDARD_UNKNOWN,
    STANDARD_NTSC_M,
    STANDARD_NTSC_J,
    STANDARD_PAL
};

const char *DescribeVideoStandard(VideoStandard standard);

struct TvMode
{
    VideoStandard standard;
    bool is_60hz; // For PAL
};
// The VideoMode action's: "NTSC", "NTSC M", "NTSC J", "PAL50", "PAL60", or "PAL" with
// "60" as its rate. False for anything else.
bool ParseTvMode(const std::string &name, const std::string &rate, TvMode &mode);

// As the entries of the menu are written: "NTSC M", "NTSC J" or "PAL", empty if it's unknown
const char *TvStandardName(VideoStandard standard);
// The region of the games made for it, 0 if it's unknown
unsigned int GameRegionOf(VideoStandard standard);

// The console's settings before they were changed, kept in a file until it's
// clear whether they stay
struct OldVideoSettings
{
    enum Reason
    {
        TRIAL, // New ones to try: if nobody sees the picture these come back
        GAME   // Changed for a game: these always come back
    };
    Reason reason;
    VideoStandard standard;
    unsigned int flags;
};

std::string FormatOldVideo(const OldVideoSettings &old);
bool ParseOldVideo(const std::string &text, OldVideoSettings &old);

// What a game for these regions (XbeInfo::region) needs. current if that is one
// of them, or if the regions say nothing.
VideoStandard StandardForGame(VideoStandard current, unsigned int regions);

#endif // VIDEO_STANDARD_H_
