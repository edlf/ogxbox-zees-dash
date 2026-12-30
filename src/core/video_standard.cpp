#include "video_standard.h"
#include "json_document.h"
#include "parse_error.h"
#include "text_utils.h"
#include "translation.h"

static const unsigned int REGION_AMERICA = 1;
static const unsigned int REGION_JAPAN = 2;
static const unsigned int REGION_OTHERS = 4;

const char *DescribeVideoStandard(VideoStandard standard)
{
    switch (standard)
    {
    case STANDARD_NTSC_M:
        return Translated("NTSC (America)");
    case STANDARD_NTSC_J:
        return Translated("NTSC (Japan)");
    case STANDARD_PAL:
        return Translated("PAL (Europe, Australia)");
    default:
        return Translated("unknown");
    }
}

bool ParseTvMode(const std::string &name, const std::string &rate, TvMode &mode)
{
    struct NamedMode
    {
        const char *name;
        TvMode mode;
    };
    static const NamedMode modes[] = {{"NTSC", {STANDARD_NTSC_M, false}},
                                      {"NTSC M", {STANDARD_NTSC_M, false}},
                                      {"NTSC J", {STANDARD_NTSC_J, false}},
                                      {"PAL", {STANDARD_PAL, false}},
                                      {"PAL50", {STANDARD_PAL, false}},
                                      {"PAL60", {STANDARD_PAL, true}}};
    for (size_t i = 0; i < sizeof(modes) / sizeof(modes[0]); i++)
    {
        if (EqualsIgnoreCase(Trim(name), modes[i].name))
        {
            mode = modes[i].mode;
            mode.is_60hz = mode.is_60hz || (EqualsIgnoreCase(Trim(name), "PAL") && Trim(rate) == "60");
            return true;
        }
    }
    return false;
}

const char *TvStandardName(VideoStandard standard)
{
    switch (standard)
    {
    case STANDARD_NTSC_M:
        return "NTSC M";
    case STANDARD_NTSC_J:
        return "NTSC J";
    case STANDARD_PAL:
        return "PAL";
    default:
        return "";
    }
}

unsigned int GameRegionOf(VideoStandard standard)
{
    switch (standard)
    {
    case STANDARD_NTSC_M:
        return REGION_AMERICA;
    case STANDARD_NTSC_J:
        return REGION_JAPAN;
    case STANDARD_PAL:
        return REGION_OTHERS;
    default:
        return 0;
    }
}

VideoStandard StandardForGame(VideoStandard current, unsigned int regions)
{
    if (current == STANDARD_UNKNOWN || (regions & GameRegionOf(current)) != 0)
    {
        return current;
    }
    if (regions & REGION_AMERICA)
    {
        return STANDARD_NTSC_M;
    }
    if (regions & REGION_JAPAN)
    {
        return STANDARD_NTSC_J;
    }
    return (regions & REGION_OTHERS) ? STANDARD_PAL : current;
}

std::string FormatOldVideo(const OldVideoSettings &old)
{
    JsonValue document = JsonValue::Object();
    document.Set("forGame", JsonValue::Bool(old.reason == OldVideoSettings::GAME));
    document.Set("standard", JsonValue::Number(old.standard));
    document.Set("flags", JsonValue::Number((int)old.flags));
    return WriteJson(document);
}

bool ParseOldVideo(const std::string &text, OldVideoSettings &old)
{
    JsonValue document;
    ParseError error;
    if (!ParseJson(text, document, error))
    {
        return false;
    }
    const int standard = document.Get("standard").AsInt(-1, STANDARD_UNKNOWN, STANDARD_PAL);
    const int flags = document.Get("flags").AsInt(-1, 0, 0xFFFF);
    const bool is_for_game = document.Get("forGame").AsBool(false);
    // A trial also changes other things, on consoles with a standard of their own too
    const int lowest_standard = is_for_game ? STANDARD_NTSC_M : STANDARD_UNKNOWN;
    if (standard < lowest_standard || flags < 0)
    {
        return false;
    }
    old.reason = is_for_game ? OldVideoSettings::GAME : OldVideoSettings::TRIAL;
    old.standard = (VideoStandard)standard;
    old.flags = (unsigned int)flags;
    return true;
}
