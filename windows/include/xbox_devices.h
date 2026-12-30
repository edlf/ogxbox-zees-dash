#ifndef XBOX_DEVICES_H_
#define XBOX_DEVICES_H_

// Controllers are the PC's XInput ones, the keyboard is the window's, and
// memory units are folders in Drives

#include <windows.h>

struct XPP_DEVICE_TYPE
{
    DWORD (*find)(); // A bit for each port and slot that has one
    DWORD present;
    DWORD look_tick; // 0 before the first look
};

extern XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE;
extern XPP_DEVICE_TYPE XDEVICE_TYPE_MEMORY_UNIT_TABLE;
extern XPP_DEVICE_TYPE XDEVICE_TYPE_DEBUG_KEYBOARD_TABLE;
#define XDEVICE_TYPE_GAMEPAD (&XDEVICE_TYPE_GAMEPAD_TABLE)
#define XDEVICE_TYPE_MEMORY_UNIT (&XDEVICE_TYPE_MEMORY_UNIT_TABLE)
#define XDEVICE_TYPE_DEBUG_KEYBOARD (&XDEVICE_TYPE_DEBUG_KEYBOARD_TABLE)

#define XDEVICE_NO_SLOT 0
#define XDEVICE_TOP_SLOT 0

struct XDEVICE_PREALLOC_TYPE
{
    XPP_DEVICE_TYPE *DeviceType;
    DWORD dwPreallocCount;
};

void XInitDevices(DWORD count, XDEVICE_PREALLOC_TYPE *types);
DWORD XGetDevices(XPP_DEVICE_TYPE *type);
// Since the last call of either
BOOL XGetDeviceChanges(XPP_DEVICE_TYPE *type, DWORD *insertions, DWORD *removals);
int XGetPortCount();

#define XINPUT_GAMEPAD_DPAD_UP 0x0001
#define XINPUT_GAMEPAD_DPAD_DOWN 0x0002
#define XINPUT_GAMEPAD_DPAD_LEFT 0x0004
#define XINPUT_GAMEPAD_DPAD_RIGHT 0x0008
#define XINPUT_GAMEPAD_START 0x0010
#define XINPUT_GAMEPAD_BACK 0x0020
#define XINPUT_GAMEPAD_LEFT_THUMB 0x0040
#define XINPUT_GAMEPAD_RIGHT_THUMB 0x0080

// In bAnalogButtons
#define XINPUT_GAMEPAD_A 0
#define XINPUT_GAMEPAD_B 1
#define XINPUT_GAMEPAD_X 2
#define XINPUT_GAMEPAD_Y 3
#define XINPUT_GAMEPAD_BLACK 4
#define XINPUT_GAMEPAD_WHITE 5
#define XINPUT_GAMEPAD_LEFT_TRIGGER 6
#define XINPUT_GAMEPAD_RIGHT_TRIGGER 7
#define XINPUT_GAMEPAD_MAX_CROSSTALK 30

struct XINPUT_GAMEPAD
{
    WORD wButtons;
    BYTE bAnalogButtons[8];
    SHORT sThumbLX;
    SHORT sThumbLY;
    SHORT sThumbRX;
    SHORT sThumbRY;
};

struct XINPUT_STATE
{
    DWORD dwPacketNumber;
    XINPUT_GAMEPAD Gamepad;
};

HANDLE XInputOpen(XPP_DEVICE_TYPE *type, DWORD port, DWORD slot, void *polling);
void XInputClose(HANDLE device);
DWORD XInputGetState(HANDLE device, XINPUT_STATE *state);

struct XINPUT_DEBUG_KEYSTROKE
{
    BYTE VirtualKey;
    CHAR Ascii;
    BYTE Flags;
};

#define XINPUT_DEBUG_KEYSTROKE_FLAG_KEYUP 0x01
#define XINPUT_DEBUG_KEYSTROKE_FLAG_REPEAT 0x02

struct XINPUT_DEBUG_KEYQUEUE_PARAMETERS
{
    DWORD dwFlags;
    DWORD dwQueueSize;
    DWORD dwRepeatDelay;
    DWORD dwRepeatInterval;
};

#define XINPUT_DEBUG_KEYQUEUE_FLAG_KEYDOWN 0x01
#define XINPUT_DEBUG_KEYQUEUE_FLAG_KEYREPEAT 0x02
#define XINPUT_DEBUG_KEYQUEUE_FLAG_KEYUP 0x04

DWORD XInputDebugInitKeyboardQueue(XINPUT_DEBUG_KEYQUEUE_PARAMETERS *parameters);
// ERROR_HANDLE_EOF if there is none
DWORD XInputDebugGetKeystroke(XINPUT_DEBUG_KEYSTROKE *key);

#endif // XBOX_DEVICES_H_
