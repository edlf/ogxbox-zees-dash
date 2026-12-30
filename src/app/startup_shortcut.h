#ifndef STARTUP_SHORTCUT_H_
#define STARTUP_SHORTCUT_H_

#include "dash_config.h"
#include "gamepad_input.h"
#include "video_standard.h"

// The action of the button that is held while the dashboard starts, empty if
// there is none
std::string FindHeldShortcut(GamepadInput &input, const DashPreferences &preferences);

// For a picture that can't be seen. Back is held for it.
struct SafeStart
{
    bool is_wanted;
    VideoStandard standard; // With a trigger too: the TV's. Otherwise STANDARD_UNKNOWN.
};
SafeStart ReadSafeStart(GamepadInput &input);

#endif // STARTUP_SHORTCUT_H_
