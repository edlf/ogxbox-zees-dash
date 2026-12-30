#include "saver_settings.h"
#include "config_text.h"
#include "name_choice.h"
#include "path_utils.h"

static const int SECONDS_MAX = 36000;
static const char *const g_KindNames[SAVER_KIND_COUNT] = {"clock", "text", "video", "pictures"};

bool operator==(const SaverSettings &a, const SaverSettings &b)
{
    return a.seconds == b.seconds && a.kind == b.kind && a.text == b.text && a.video == b.video && a.pictures == b.pictures && a.keeps_music == b.keeps_music;
}

SaverSettings ReadSaverSettings(const JsonValue &document)
{
    const JsonValue &saver = document.Get("screenSaver");
    SaverSettings settings;
    settings.seconds = document.Get("screenSaverSeconds").AsInt(0, 0, SECONDS_MAX);
    settings.kind = (SaverKind)FindName(g_KindNames, SAVER_KIND_COUNT, ReadConfigText(saver, "shows"));
    settings.text = ReadConfigText(saver, "text");
    settings.video = NormalizePath(ReadConfigText(saver, "video"));
    settings.pictures = NormalizePath(ReadConfigText(saver, "pictures"));
    settings.keeps_music = saver.Get("music").AsBool(true);
    return settings;
}

void WriteSaverSettings(const SaverSettings &settings, JsonValue &document)
{
    document.Set("screenSaverSeconds", JsonValue::Number(settings.seconds));
    JsonValue &saver = document.ObjectAt("screenSaver");
    saver.Set("shows", MakeConfigText(g_KindNames[settings.kind]));
    saver.Set("text", MakeConfigText(settings.text));
    saver.Set("video", MakeConfigText(ConfigPath(settings.video)));
    saver.Set("pictures", MakeConfigText(ConfigPath(settings.pictures)));
    saver.Set("music", JsonValue::Bool(settings.keeps_music));
}

SaverKind UsableSaver(const SaverSettings &settings)
{
    const bool is_missing = (settings.kind == SAVER_TEXT && settings.text.empty()) || (settings.kind == SAVER_VIDEO && settings.video.empty()) ||
                            (settings.kind == SAVER_PICTURES && settings.pictures.empty());
    return is_missing ? SAVER_CLOCK : settings.kind;
}
