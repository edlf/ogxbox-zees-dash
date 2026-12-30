#ifndef CONSOLE_VIDEO_H_
#define CONSOLE_VIDEO_H_

// The console's own video settings, which every game uses. A change is seen when
// the next program starts.

#include "video_standard.h"

struct ConsoleVideo
{
    VideoStandard standard;
    unsigned int flags; // XC_VIDEO_FLAGS_WIDESCREEN and so on
};

bool operator==(const ConsoleVideo &a, const ConsoleVideo &b);

ConsoleVideo ReadConsoleVideo();
bool SaveConsoleVideo(const ConsoleVideo &video);

// Saves video, to try it: the dashboard asks at its next start whether the
// picture is right, see FinishVideoTrial(). False, and nothing changed, if it
// can't be saved.
bool StartVideoTrial(const ConsoleVideo &video);
bool IsVideoTrialPending();
// Keeps the new settings, or brings the old ones back
void FinishVideoTrial(bool keep);

// The standard a game for these regions needs, until the dashboard runs again or
// the console is turned off
void SwitchVideoForGame(unsigned int regions);
void RestoreVideoAfterGame();

#endif // CONSOLE_VIDEO_H_
