#include "startup_shortcut.h"
#include <algorithm>

static const DWORD FIRST_REPORT_WAIT_MS = 300; // Pads say nothing at first
static const int NO_ANALOG = -2;               // Never read, unlike -1

struct ShortcutInput
{
    int digital;
    int analog;
};

static const ShortcutInput g_ShortcutInputs[SHORTCUT_HELD_COUNT] = {
    {0, XINPUT_GAMEPAD_A},
    {0, XINPUT_GAMEPAD_B},
    {0, XINPUT_GAMEPAD_X},
    {0, XINPUT_GAMEPAD_Y},
    {0, XINPUT_GAMEPAD_BLACK},
    {0, XINPUT_GAMEPAD_WHITE},
    {XINPUT_GAMEPAD_START, NO_ANALOG},
};

static bool wait_for_press(GamepadInput &input)
{
    const DWORD start = GetTickCount();
    while (!input.Read() || !input.AnyPressed())
    {
        if (GetTickCount() - start >= FIRST_REPORT_WAIT_MS)
        {
            return false;
        }
        Sleep(10);
    }
    return true;
}

SafeStart ReadSafeStart(GamepadInput &input)
{
    SafeStart start = {wait_for_press(input) && (input.DigitalButtons() & XINPUT_GAMEPAD_BACK) != 0, STANDARD_UNKNOWN};
    if (start.is_wanted && input.IsAnalogHeld(XINPUT_GAMEPAD_RIGHT_TRIGGER))
    {
        start.standard = STANDARD_NTSC_M;
    }
    else if (start.is_wanted && input.IsAnalogHeld(XINPUT_GAMEPAD_LEFT_TRIGGER))
    {
        start.standard = STANDARD_PAL;
    }
    return start;
}

std::string FindHeldShortcut(GamepadInput &input, const DashPreferences &preferences)
{
    const std::string *end = preferences.shortcuts + SHORTCUT_HELD_COUNT;
    if (std::count(preferences.shortcuts, end, std::string()) == SHORTCUT_HELD_COUNT)
    {
        return "";
    }
    if (!wait_for_press(input))
    {
        return "";
    }
    std::string action;
    for (int i = 0; i < SHORTCUT_HELD_COUNT; i++)
    {
        const ShortcutInput &button = g_ShortcutInputs[i];
        if (input.AnalogButton() == button.analog || (input.DigitalButtons() & button.digital) != 0)
        {
            action = preferences.shortcuts[i];
        }
    }
    input.WaitForRelease();
    return action;
}
