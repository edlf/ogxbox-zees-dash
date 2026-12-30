#include "disc_settings.h"
#include "config_text.h"
#include "path_utils.h"

static const char *const g_KindKeys[DISC_KIND_COUNT] = {"games", "videos", "audio", "data"};

bool operator==(const DiscPreferences &a, const DiscPreferences &b)
{
    bool same = true;
    for (int i = 0; i < DISC_KIND_COUNT; i++)
    {
        same = same && a.kinds[i].auto_start == b.kinds[i].auto_start && a.kinds[i].program == b.kinds[i].program;
    }
    return same;
}

// Before there were settings for each kind
static DiscPreferences read_old_preferences(const JsonValue &document)
{
    DiscPreferences preferences;
    const bool opens_others = document.Get("autoOpenDiscs").AsBool(false);
    for (int i = 0; i < DISC_KIND_COUNT; i++)
    {
        preferences.kinds[i].auto_start = (i == DISC_GAME) ? document.Get("autoLaunchGames").AsBool(false) : opens_others;
    }
    preferences.kinds[DISC_VIDEO].program = ReadConfigText(document, "dvdPlayer");
    return preferences;
}

DiscPreferences ReadDiscPreferences(const JsonValue &document)
{
    DiscPreferences preferences = read_old_preferences(document);
    const JsonValue &discs = document.Get("discs");
    for (int i = 0; i < DISC_KIND_COUNT; i++)
    {
        DiscSettings &kind = preferences.kinds[i];
        const JsonValue &written = discs.Get(g_KindKeys[i]);
        kind.auto_start = written.Get("autoStart").AsBool(kind.auto_start);
        kind.program = NormalizePath(ReadConfigText(written, "program", kind.program.c_str()));
    }
    return preferences;
}

void WriteDiscPreferences(const DiscPreferences &preferences, JsonValue &document)
{
    JsonValue &discs = document.ObjectAt("discs");
    for (int i = 0; i < DISC_KIND_COUNT; i++)
    {
        const DiscSettings &kind = preferences.kinds[i];
        JsonValue &written = discs.ObjectAt(g_KindKeys[i]);
        written.Set("autoStart", JsonValue::Bool(kind.auto_start));
        if (i != DISC_GAME)
        {
            written.Set("program", MakeConfigText(ConfigPath(kind.program)));
        }
    }
    document.Remove("autoLaunchGames");
    document.Remove("autoOpenDiscs");
    document.Remove("dvdPlayer");
}
