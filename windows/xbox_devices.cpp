#include "dashboard_window.h"
#include "drive_folders.h"
#include "pc_gamepad.h"
#include "xdevice_remote.h"
#include <xtl.h>

static const int PORT_COUNT = 4;
static const int SECOND_SLOT_SHIFT = 16; // In the masks, after the first slots
// Looking for controllers that aren't there takes Windows long
static const DWORD LOOK_INTERVAL_MS = 1000;
static const BYTE FULLY_PRESSED = 255;

static DWORD find_gamepads()
{
    DWORD present = 0;
    PcGamepad pad;
    for (int port = 0; port < PORT_COUNT; port++)
    {
        present |= ReadPcGamepad(port, pad) ? 1 << port : 0;
    }
    return present;
}

static DWORD find_memory_units()
{
    DWORD present = 0;
    for (int i = 0; i < EXTERNAL_PLACES; i++)
    {
        const bool is_there = IsPcFolder(MemoryUnitFolder(i)) || IsPcFile(UsbImageFile(i));
        present |= is_there ? 1 << (i / 2 + ((i % 2 == XDEVICE_TOP_SLOT) ? 0 : SECOND_SLOT_SHIFT)) : 0;
    }
    return present;
}

static DWORD find_keyboard()
{
    return 1;
}

static DWORD find_nothing()
{
    return 0;
}

XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE = {find_gamepads};
XPP_DEVICE_TYPE XDEVICE_TYPE_MEMORY_UNIT_TABLE = {find_memory_units};
XPP_DEVICE_TYPE XDEVICE_TYPE_DEBUG_KEYBOARD_TABLE = {find_keyboard};
extern "C" XPP_DEVICE_TYPE XDEVICE_TYPE_IR_REMOTE_TABLE = {find_nothing};

void XInitDevices(DWORD, XDEVICE_PREALLOC_TYPE *)
{
}

int XGetPortCount()
{
    return PORT_COUNT;
}

DWORD XGetDevices(XPP_DEVICE_TYPE *type)
{
    const DWORD now = GetTickCount();
    if (type->look_tick == 0 || now - type->look_tick >= LOOK_INTERVAL_MS)
    {
        type->look_tick = now;
        type->present = type->find();
    }
    return type->present;
}

BOOL XGetDeviceChanges(XPP_DEVICE_TYPE *type, DWORD *insertions, DWORD *removals)
{
    const DWORD before = type->present;
    const DWORD now = XGetDevices(type);
    *insertions = now & ~before;
    *removals = before & ~now;
    return now != before;
}

// The port, from 1: a handle can't be NULL
HANDLE XInputOpen(XPP_DEVICE_TYPE *, DWORD port, DWORD, void *)
{
    return (HANDLE)(ULONG_PTR)(port + 1);
}

void XInputClose(HANDLE)
{
}

DWORD XInputGetState(HANDLE device, XINPUT_STATE *state)
{
    PcGamepad pad;
    if (!ReadPcGamepad((int)(ULONG_PTR)device - 1, pad))
    {
        return ERROR_DEVICE_NOT_CONNECTED;
    }
    memset(state, 0, sizeof(*state));
    state->dwPacketNumber = pad.packet;
    // It's for the program in front
    if (!IsWindowInFront())
    {
        return ERROR_SUCCESS;
    }
    XINPUT_GAMEPAD &xbox_pad = state->Gamepad;
    xbox_pad.wButtons = pad.buttons & PC_BUTTON_DPAD_AND_MENU;
    xbox_pad.bAnalogButtons[XINPUT_GAMEPAD_A] = (pad.buttons & PC_BUTTON_A) ? FULLY_PRESSED : 0;
    xbox_pad.bAnalogButtons[XINPUT_GAMEPAD_B] = (pad.buttons & PC_BUTTON_B) ? FULLY_PRESSED : 0;
    xbox_pad.bAnalogButtons[XINPUT_GAMEPAD_X] = (pad.buttons & PC_BUTTON_X) ? FULLY_PRESSED : 0;
    xbox_pad.bAnalogButtons[XINPUT_GAMEPAD_Y] = (pad.buttons & PC_BUTTON_Y) ? FULLY_PRESSED : 0;
    xbox_pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE] = (pad.buttons & PC_BUTTON_LEFT_SHOULDER) ? FULLY_PRESSED : 0;
    xbox_pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK] = (pad.buttons & PC_BUTTON_RIGHT_SHOULDER) ? FULLY_PRESSED : 0;
    xbox_pad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER] = pad.left_trigger;
    xbox_pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] = pad.right_trigger;
    xbox_pad.sThumbLX = pad.left_x;
    xbox_pad.sThumbLY = pad.left_y;
    xbox_pad.sThumbRX = pad.right_x;
    xbox_pad.sThumbRY = pad.right_y;
    return ERROR_SUCCESS;
}

DWORD XInputDebugInitKeyboardQueue(XINPUT_DEBUG_KEYQUEUE_PARAMETERS *)
{
    return ERROR_SUCCESS;
}

DWORD XInputDebugGetKeystroke(XINPUT_DEBUG_KEYSTROKE *key)
{
    return TakeWindowKey(*key) ? ERROR_SUCCESS : ERROR_HANDLE_EOF;
}
