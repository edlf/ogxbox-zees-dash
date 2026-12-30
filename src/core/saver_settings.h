#ifndef SAVER_SETTINGS_H_
#define SAVER_SETTINGS_H_

#include "json_document.h"
#include <string>

enum SaverKind
{
    SAVER_CLOCK,
    SAVER_TEXT,
    SAVER_VIDEO,
    SAVER_PICTURES,
    SAVER_KIND_COUNT
};

struct SaverSettings
{
    int seconds; // Without a button until it starts, 0: off
    SaverKind kind;
    std::string text;
    std::string video;    // A file
    std::string pictures; // A folder
    bool keeps_music;     // Otherwise it's silent meanwhile
};

bool operator==(const SaverSettings &a, const SaverSettings &b);

SaverSettings ReadSaverSettings(const JsonValue &document);
void WriteSaverSettings(const SaverSettings &settings, JsonValue &document);

// The clock when what it needs isn't set
SaverKind UsableSaver(const SaverSettings &settings);

#endif // SAVER_SETTINGS_H_
