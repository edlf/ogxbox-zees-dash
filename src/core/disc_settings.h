#ifndef DISC_SETTINGS_H_
#define DISC_SETTINGS_H_

#include "json_document.h"
#include <string>

enum DiscKind
{
    DISC_GAME,
    DISC_VIDEO,
    DISC_AUDIO,
    DISC_DATA,
    DISC_UNKNOWN, // Or taken out
    DISC_KIND_COUNT = DISC_UNKNOWN
};

// What happens with a kind of disc
struct DiscSettings
{
    bool auto_start;     // When it's inserted
    std::string program; // Opens it. Empty: the dashboard, if it can. Games start themselves.
};

struct DiscPreferences
{
    DiscSettings kinds[DISC_KIND_COUNT];
};

bool operator==(const DiscPreferences &a, const DiscPreferences &b);

DiscPreferences ReadDiscPreferences(const JsonValue &document);
void WriteDiscPreferences(const DiscPreferences &preferences, JsonValue &document);

#endif // DISC_SETTINGS_H_
