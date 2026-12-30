#include "dvd_remote.h"
#include "array_length.h"
#include "xdevice_remote.h"

struct RemoteButton
{
    RemoteKey key;
    int digital;
    int analog;
};

static const RemoteButton g_Buttons[] = {
    {REMOTE_KEY_UP, XINPUT_GAMEPAD_DPAD_UP, -1},
    {REMOTE_KEY_DOWN, XINPUT_GAMEPAD_DPAD_DOWN, -1},
    {REMOTE_KEY_LEFT, XINPUT_GAMEPAD_DPAD_LEFT, -1},
    {REMOTE_KEY_RIGHT, XINPUT_GAMEPAD_DPAD_RIGHT, -1},
    {REMOTE_KEY_SELECT, 0, XINPUT_GAMEPAD_A},
    {REMOTE_KEY_BACK, 0, XINPUT_GAMEPAD_B},
    {REMOTE_KEY_DISPLAY, 0, XINPUT_GAMEPAD_X},
    {REMOTE_KEY_INFO, 0, XINPUT_GAMEPAD_Y},
    {REMOTE_KEY_MENU, XINPUT_GAMEPAD_START, -1},
    {REMOTE_KEY_TITLE, XINPUT_GAMEPAD_BACK, -1},
    {REMOTE_KEY_REVERSE, 0, XINPUT_GAMEPAD_WHITE},
    {REMOTE_KEY_FORWARD, 0, XINPUT_GAMEPAD_BLACK},
};

static RemoteButton button_of(int key)
{
    static const RemoteButton none = {REMOTE_KEY_NONE, 0, -1};
    for (size_t i = 0; i < ArrayLength(g_Buttons); i++)
    {
        if (g_Buttons[i].key == key)
        {
            return g_Buttons[i];
        }
    }
    return none;
}

DvdRemote::DvdRemote() : m_device(NULL), m_port(0), m_packet(0), m_key(REMOTE_KEY_NONE), m_is_new(false)
{
}

int DvdRemote::DigitalButtons() const
{
    return button_of(m_key).digital;
}

int DvdRemote::AnalogButton() const
{
    return button_of(m_key).analog;
}

MusicControl DvdRemote::HeldMusicControl() const
{
    switch (m_key)
    {
    case REMOTE_KEY_PLAY:
    case REMOTE_KEY_PAUSE:
        return MUSIC_CONTROL_PAUSE;
    case REMOTE_KEY_STOP:
        return MUSIC_CONTROL_STOP;
    case REMOTE_KEY_SKIP_FORWARD:
        return MUSIC_CONTROL_NEXT_SONG;
    case REMOTE_KEY_SKIP_BACK:
        return MUSIC_CONTROL_PREVIOUS_SONG;
    default:
        return MUSIC_CONTROL_NONE;
    }
}

void DvdRemote::UpdateConnection()
{
    DWORD inserted = 0;
    DWORD removed = 0;
    XGetDeviceChanges(XDEVICE_TYPE_IR_REMOTE, &inserted, &removed);
    if (m_device != NULL && (removed & (1 << m_port)))
    {
        XInputClose(m_device);
        m_device = NULL;
    }
    const DWORD present = (m_device == NULL) ? XGetDevices(XDEVICE_TYPE_IR_REMOTE) : 0;
    for (int port = 0; port < XGetPortCount() && m_device == NULL; port++)
    {
        if (present & (1 << port))
        {
            m_device = XInputOpen(XDEVICE_TYPE_IR_REMOTE, port, XDEVICE_NO_SLOT, NULL);
            m_port = port;
            m_packet = 0;
        }
    }
}

void DvdRemote::Read()
{
    XINPUT_STATE state = {0};
    if (m_device == NULL || XInputGetState(m_device, &state) != ERROR_SUCCESS || state.dwPacketNumber == m_packet)
    {
        return;
    }
    m_packet = state.dwPacketNumber;
    // Where a pad has its digital buttons. The upper byte is the same for all keys.
    m_hold.Report(state.Gamepad.wButtons & 0xFF, GetTickCount());
}

void DvdRemote::Update()
{
    UpdateConnection();
    Read();
    const int key = m_hold.Held(GetTickCount());
    m_is_new = key != m_key;
    m_key = key;
}
