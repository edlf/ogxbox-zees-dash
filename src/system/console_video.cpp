#include "console_video.h"
#include "drives.h"
#include "factory_video.h"
#include "files.h"
#include "path_utils.h"
#include "stored_settings.h"

static const int FLAGS_SHIFT = 16; // XGetVideoFlags()'s are in the upper half
static const ULONG FLAGS_CHANGED = XC_VIDEO_FLAGS_WIDESCREEN | XC_VIDEO_FLAGS_LETTERBOX | XC_VIDEO_FLAGS_HDTV_480p | XC_VIDEO_FLAGS_HDTV_720p |
                                   XC_VIDEO_FLAGS_HDTV_1080i | XC_VIDEO_FLAGS_PAL_60Hz;

static const char OLD_VIDEO_FILE[] = "OldVideo.json";
static const size_t OLD_VIDEO_MAX_SIZE = 1024;

// Standard, lines and refresh rate, as the factory writes them
static ULONG standard_value(VideoStandard standard)
{
    switch (standard)
    {
    case STANDARD_NTSC_J:
        return 0x00400200;
    case STANDARD_PAL:
        return 0x00800300;
    default:
        return 0x00400100;
    }
}

bool operator==(const ConsoleVideo &a, const ConsoleVideo &b)
{
    return a.standard == b.standard && a.flags == b.flags;
}

// XGetVideoFlags() leaves out what the cable that is plugged in can't show, and
// saving that would turn it off for good
static unsigned int read_flags()
{
    return (ReadStoredNumber(STORED_VIDEO) >> FLAGS_SHIFT) & FLAGS_CHANGED;
}

ConsoleVideo ReadConsoleVideo()
{
    ConsoleVideo video = {STANDARD_UNKNOWN, read_flags()};
    switch (XGetVideoStandard())
    {
    case XC_VIDEO_STANDARD_NTSC_M:
        video.standard = STANDARD_NTSC_M;
        break;
    case XC_VIDEO_STANDARD_NTSC_J:
        video.standard = STANDARD_NTSC_J;
        break;
    case XC_VIDEO_STANDARD_PAL_I:
        video.standard = STANDARD_PAL;
        break;
    default:
        break;
    }
    return video;
}

bool SaveConsoleVideo(const ConsoleVideo &video)
{
    const ConsoleVideo now = ReadConsoleVideo();
    bool ok = true;
    if (video.standard != now.standard && video.standard != STANDARD_UNKNOWN)
    {
        // Most kernels refuse to change what the factory set
        const ULONG value = standard_value(video.standard);
        ok = SaveStoredNumber(STORED_VIDEO_STANDARD, value) || SaveFactoryVideo(value);
    }
    if (video.flags != now.flags)
    {
        unsigned int value = 0;
        ok = ok && ReadStoredNumber(STORED_VIDEO, value) &&
             SaveStoredNumber(STORED_VIDEO, (value & ~(FLAGS_CHANGED << FLAGS_SHIFT)) | (video.flags << FLAGS_SHIFT));
    }
    return ok;
}

static std::string old_video_path()
{
    return JoinPath(LastingFolder(), OLD_VIDEO_FILE);
}

static bool read_old_video(OldVideoSettings &old)
{
    std::string text;
    return FileExists(old_video_path()) && ReadTextFile(old_video_path(), OLD_VIDEO_MAX_SIZE, text) && ParseOldVideo(text, old);
}

// Before a change: without them nothing is changed. Those that are kept already
// are older, and stay.
static bool keep_old_video(OldVideoSettings::Reason reason)
{
    const ConsoleVideo now = ReadConsoleVideo();
    OldVideoSettings old = {reason, now.standard, now.flags};
    MakeFolder(LastingFolder());
    return read_old_video(old) || WriteTextFile(old_video_path(), FormatOldVideo(old));
}

bool StartVideoTrial(const ConsoleVideo &video)
{
    return keep_old_video(OldVideoSettings::TRIAL) && SaveConsoleVideo(video);
}

bool IsVideoTrialPending()
{
    OldVideoSettings old;
    return read_old_video(old) && old.reason == OldVideoSettings::TRIAL;
}

void FinishVideoTrial(bool keep)
{
    bool finished = keep;
    OldVideoSettings old;
    if (!keep && read_old_video(old))
    {
        const ConsoleVideo video = {old.standard, old.flags};
        finished = SaveConsoleVideo(video);
    }
    // Otherwise the file stays, for the next try
    if (finished)
    {
        RemoveFile(old_video_path());
    }
}

void SwitchVideoForGame(unsigned int regions)
{
    const VideoStandard current = ReadConsoleVideo().standard;
    const VideoStandard needed = StandardForGame(current, regions);
    if (needed != current && !IsVideoTrialPending() && keep_old_video(OldVideoSettings::GAME))
    {
        SetFactoryVideoForNow(standard_value(needed));
    }
}

void RestoreVideoAfterGame()
{
    OldVideoSettings old;
    if (read_old_video(old) && old.reason == OldVideoSettings::GAME)
    {
        SetFactoryVideoForNow(standard_value(old.standard));
        RemoveFile(old_video_path());
    }
}
