#include "pc_gamepad.h"
#include <windows.h>
#include <xinput.h>

bool ReadPcGamepad(int place, PcGamepad &pad)
{
    XINPUT_STATE state;
    if (XInputGetState(place, &state) != ERROR_SUCCESS)
    {
        return false;
    }
    pad.packet = state.dwPacketNumber;
    pad.buttons = state.Gamepad.wButtons;
    pad.left_trigger = state.Gamepad.bLeftTrigger;
    pad.right_trigger = state.Gamepad.bRightTrigger;
    pad.left_x = state.Gamepad.sThumbLX;
    pad.left_y = state.Gamepad.sThumbLY;
    pad.right_x = state.Gamepad.sThumbRX;
    pad.right_y = state.Gamepad.sThumbRY;
    return true;
}
