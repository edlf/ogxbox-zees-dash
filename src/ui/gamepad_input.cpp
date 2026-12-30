#include "gamepad_input.h"
#include <stdlib.h>
#include <string.h>

static const DWORD REPEAT_DELAY_MS = 300; // Before a held D-pad starts repeating
static const DWORD REPEAT_RATE_MS = 120;  // Between repeats
static const int ANALOG_BUTTON_COUNT = 8;
static const int STICK_THRESHOLD = 20000; // Of 32767, so a worn stick doesn't move by itself
static const int FULL_PUSH = 28000; // For the right stick, so leaning on it does nothing
static const int REMOTE_PRESS_READS = 3;

int DpadRepeat::Step(int direction)
{
    if (direction == 0)
    {
        m_held = 0;
        m_repeating = false;
        return 0;
    }

    const DWORD now = GetTickCount();
    const bool new_press = (direction != m_held);
    m_held = direction;

    if (new_press || now - m_last_move >= (m_repeating ? REPEAT_RATE_MS : REPEAT_DELAY_MS))
    {
        m_repeating = !new_press;
        m_last_move = now;
        return direction;
    }

    return 0;
}

GamepadInput::GamepadInput()
    : m_press_listener(NULL), m_was_pressed(false), m_music_control(MUSIC_CONTROL_NONE), m_held_music_control(MUSIC_CONTROL_NONE), m_analog_button(-1),
      m_digital_buttons(0), m_waiting_for_release(false), m_last_press_tick(GetTickCount()), m_remote_digital(0), m_remote_analog(-1), m_remote_reads(0)
{
    memset(m_pads, 0, sizeof(m_pads));
}

void GamepadInput::OpenPresentDevices()
{
    m_keyboard.Start();
    const DWORD present = XGetDevices(XDEVICE_TYPE_GAMEPAD);
    for (int port = 0; port < PORT_COUNT; port++)
    {
        if (present & (1 << port))
        {
            m_pads[port] = XInputOpen(XDEVICE_TYPE_GAMEPAD, port, XDEVICE_NO_SLOT, 0);
        }
    }
}

bool GamepadInput::Read()
{
    const bool pressed = ReadFirstPressed();
    if (pressed || m_keyboard.TypedCharacter() != 0 || m_dvd_remote.TypedDigit() != 0)
    {
        m_last_press_tick = GetTickCount();
    }
    if (pressed && !m_was_pressed && m_press_listener != NULL)
    {
        m_press_listener->OnPress(m_digital_buttons, m_analog_button);
    }
    m_was_pressed = pressed;
    if (m_waiting_for_release)
    {
        if (!pressed)
        {
            m_waiting_for_release = false;
        }
        m_analog_button = -1;
        m_digital_buttons = 0;
        return false;
    }
    return true;
}

void GamepadInput::WaitForRelease()
{
    m_waiting_for_release = true;
}

void GamepadInput::PressRemotely(int digital_buttons, int analog_button)
{
    m_remote_digital = digital_buttons;
    m_remote_analog = analog_button;
    m_remote_reads = REMOTE_PRESS_READS;
}

bool GamepadInput::TakeRemotePress()
{
    if (m_remote_reads == 0)
    {
        return false;
    }
    m_remote_reads--;
    m_digital_buttons = m_remote_digital;
    m_analog_button = m_remote_analog;
    return true;
}

bool GamepadInput::TakeHeldKey()
{
    m_digital_buttons = m_keyboard.Held().digital;
    m_analog_button = m_keyboard.Held().analog;
    if (!AnyPressed())
    {
        m_digital_buttons = m_dvd_remote.DigitalButtons();
        m_analog_button = m_dvd_remote.AnalogButton();
    }
    return AnyPressed();
}

char GamepadInput::TypedCharacter() const
{
    if (m_waiting_for_release)
    {
        return 0;
    }
    return (m_keyboard.TypedCharacter() != 0) ? m_keyboard.TypedCharacter() : m_dvd_remote.TypedDigit();
}

int GamepadInput::PageStep() const
{
    const bool back = m_analog_button == XINPUT_GAMEPAD_LEFT_TRIGGER || (m_digital_buttons & KEY_BUTTON_PAGE_UP) != 0;
    const bool on = m_analog_button == XINPUT_GAMEPAD_RIGHT_TRIGGER || (m_digital_buttons & KEY_BUTTON_PAGE_DOWN) != 0;
    return back ? -1 : on ? 1 : 0;
}

void GamepadInput::SetTyping(TypingMode mode)
{
    m_keyboard.SetTyping(mode);
}

// The left stick, pushed far enough, as D-pad buttons
static int stick_directions(const XINPUT_GAMEPAD &pad)
{
    int buttons = 0;
    buttons |= (pad.sThumbLY > STICK_THRESHOLD) ? XINPUT_GAMEPAD_DPAD_UP : 0;
    buttons |= (pad.sThumbLY < -STICK_THRESHOLD) ? XINPUT_GAMEPAD_DPAD_DOWN : 0;
    buttons |= (pad.sThumbLX < -STICK_THRESHOLD) ? XINPUT_GAMEPAD_DPAD_LEFT : 0;
    buttons |= (pad.sThumbLX > STICK_THRESHOLD) ? XINPUT_GAMEPAD_DPAD_RIGHT : 0;
    return buttons;
}

// Pads come and go: removals first, so one replugged between two polls
// is reopened
void GamepadInput::UpdatePads()
{
    DWORD insertions = 0;
    DWORD removals = 0;
    if (!XGetDeviceChanges(XDEVICE_TYPE_GAMEPAD, &insertions, &removals))
    {
        return;
    }

    for (int port = 0; port < PORT_COUNT; port++)
    {
        const DWORD mask = 1 << port;
        if ((removals & mask) && m_pads[port] != NULL)
        {
            XInputClose(m_pads[port]);
            m_pads[port] = NULL;
        }
        if ((insertions & mask) && m_pads[port] == NULL)
        {
            m_pads[port] = XInputOpen(XDEVICE_TYPE_GAMEPAD, port, XDEVICE_NO_SLOT, 0);
        }
    }
}

DWORD GamepadInput::PadPorts() const
{
    DWORD ports = 0;
    for (int port = 0; port < PORT_COUNT; port++)
    {
        ports |= (m_pads[port] != NULL) ? 1 << port : 0;
    }
    return ports;
}

// Cleared first: a failed read (pad pulled out) leaves stale state. False if
// the pad is gone or the read failed.
bool GamepadInput::ReadPad(int port, XINPUT_STATE *state)
{
    memset(state, 0, sizeof(*state));
    if (m_pads[port] == NULL)
    {
        return false;
    }

    if (XInputGetState(m_pads[port], state) != ERROR_SUCCESS)
    {
        memset(state, 0, sizeof(*state));
        return false;
    }
    return true;
}

static MusicControl music_control_of(const XINPUT_GAMEPAD &pad)
{
    if (pad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB)
    {
        return MUSIC_CONTROL_PAUSE;
    }
    if (abs(pad.sThumbRX) > FULL_PUSH)
    {
        return (pad.sThumbRX > 0) ? MUSIC_CONTROL_NEXT_SONG : MUSIC_CONTROL_PREVIOUS_SONG;
    }
    if (abs(pad.sThumbRY) > FULL_PUSH)
    {
        return (pad.sThumbRY > 0) ? MUSIC_CONTROL_NEXT_FOLDER : MUSIC_CONTROL_PREVIOUS_FOLDER;
    }
    return MUSIC_CONTROL_NONE;
}

void GamepadInput::ReadMusicControl()
{
    MusicControl held = m_keyboard.HeldMusicControl();
    held = (held == MUSIC_CONTROL_NONE) ? m_dvd_remote.HeldMusicControl() : held;
    for (int port = 0; port < PORT_COUNT && held == MUSIC_CONTROL_NONE; port++)
    {
        XINPUT_STATE state;
        held = ReadPad(port, &state) ? music_control_of(state.Gamepad) : MUSIC_CONTROL_NONE;
    }
    if (held != MUSIC_CONTROL_NONE && m_held_music_control == MUSIC_CONTROL_NONE)
    {
        m_music_control = held;
    }
    m_held_music_control = held;
}

MusicControl GamepadInput::TakeMusicControl()
{
    const MusicControl control = m_music_control;
    m_music_control = MUSIC_CONTROL_NONE;
    return control;
}

// The first pad with something pressed, in port order. False if nothing is.
bool GamepadInput::ReadFirstPressed()
{
    m_analog_button = -1;
    m_digital_buttons = 0;
    UpdatePads();
    m_keyboard.Update();
    m_dvd_remote.Update();
    ReadMusicControl();
    if (TakeRemotePress() || TakeHeldKey())
    {
        return true;
    }

    for (int port = 0; port < PORT_COUNT; port++)
    {
        XINPUT_STATE state;
        if (ReadPad(port, &state) && TakePressed(state))
        {
            return true;
        }
    }
    return false;
}

bool GamepadInput::IsAnalogHeld(int button)
{
    for (int port = 0; port < PORT_COUNT; port++)
    {
        XINPUT_STATE state;
        if (ReadPad(port, &state) && state.Gamepad.bAnalogButtons[button] > XINPUT_GAMEPAD_MAX_CROSSTALK)
        {
            return true;
        }
    }
    return m_keyboard.Held().analog == button;
}

// Digital buttons first; analog ones count above XINPUT_GAMEPAD_MAX_CROSSTALK
// (worn pads report small values at rest). False if nothing is pressed.
bool GamepadInput::TakePressed(const XINPUT_STATE &state)
{
    const int digital = (state.Gamepad.wButtons & ~XINPUT_GAMEPAD_LEFT_THUMB) | stick_directions(state.Gamepad);
    if (digital != 0)
    {
        m_digital_buttons = digital;
        return true;
    }

    for (int button = 0; button < ANALOG_BUTTON_COUNT; button++)
    {
        if (state.Gamepad.bAnalogButtons[button] > XINPUT_GAMEPAD_MAX_CROSSTALK)
        {
            m_analog_button = button;
            return true;
        }
    }
    return false;
}
