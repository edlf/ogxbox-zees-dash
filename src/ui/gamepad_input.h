#ifndef GAMEPAD_INPUT_H_
#define GAMEPAD_INPUT_H_

#include "dvd_remote.h"
#include "music_control.h"
#include "usb_keyboard.h"

// Held D-pad repeat, timed so screens keep drawing. Step() runs once per
// frame with the direction held and returns the move: at once, then after
// a delay, repeating.
class DpadRepeat
{
  public:
    DpadRepeat() : m_held(0), m_last_move(0), m_repeating(false)
    {
    }
    int Step(int direction);

  private:
    int m_held;
    DWORD m_last_move;
    bool m_repeating;
};

// Told once about each press, not while it's held
class PressListener
{
  public:
    virtual ~PressListener()
    {
    }
    // As GamepadInput::DigitalButtons() and AnalogButton()
    virtual void OnPress(int digital_buttons, int analog_button) = 0;
};

// The controllers in the four ports, a USB keyboard and the DVD remote, which come and go,
// and what is pressed
class GamepadInput
{
  public:
    GamepadInput();

    // At startup, once the devices are enumerated; later ones are picked up
    // while reading
    void OpenPresentDevices();
    // A bit for each port with a controller. XGetDevices() would make the console
    // forget that something was just plugged in.
    DWORD PadPorts() const;
    // The same for the keyboard that is used
    DWORD KeyboardPorts() const
    {
        return m_keyboard.Ports();
    }

    // NULL for none
    void SetPressListener(PressListener *listener)
    {
        m_press_listener = listener;
    }

    // Reads the first pad with something pressed. False (and nothing pressed)
    // while waiting for a release, see WaitForRelease().
    bool Read();
    // Ignore everything until all buttons are released, so a held button
    // counts once and never carries over to the next screen
    void WaitForRelease();
    // As if a pad's buttons were held for a moment; analog -1 for none
    void PressRemotely(int digital_buttons, int analog_button);

    // What the music should do since the last call: once for each push of a stick or key
    MusicControl TakeMusicControl();

    // XINPUT_GAMEPAD_A and so on, -1 if none
    int AnalogButton() const
    {
        return m_analog_button;
    }
    // XINPUT_GAMEPAD_DPAD_UP and so on, or a KEY_BUTTON_FIRST and so on
    int DigitalButtons() const
    {
        return m_digital_buttons;
    }
    // To the picture or video before or after: -1 for LT and Page Up, 1 for RT and Page Down, or 0
    int PageStep() const;
    // GetTickCount() when something was last pressed
    DWORD LastPressTick() const
    {
        return m_last_press_tick;
    }
    // Unless it's off, the USB keyboard writes: see TypedCharacter()
    void SetTyping(TypingMode mode);
    // Counts as a press: no screen saver while something plays
    void StayAwake()
    {
        m_last_press_tick = GetTickCount();
    }
    // Written since the last read, 0 if none. '\b' to delete one, others see
    // TypingMode. The DVD remote's digits come always.
    char TypedCharacter() const;
    // On any pad, also with others at the same time, unlike AnalogButton()
    bool IsAnalogHeld(int button);
    bool AnyPressed() const
    {
        return m_analog_button >= 0 || m_digital_buttons != 0;
    }

  private:
    static const int PORT_COUNT = 4;

    void UpdatePads();
    bool ReadPad(int port, XINPUT_STATE *state);
    bool ReadFirstPressed();
    bool TakePressed(const XINPUT_STATE &state);
    bool TakeHeldKey();
    bool TakeRemotePress();
    void ReadMusicControl();

    PressListener *m_press_listener;
    bool m_was_pressed;
    MusicControl m_music_control; // Not taken yet
    MusicControl m_held_music_control;
    HANDLE m_pads[PORT_COUNT];
    UsbKeyboard m_keyboard;
    DvdRemote m_dvd_remote;
    int m_analog_button;
    int m_digital_buttons;
    bool m_waiting_for_release;
    DWORD m_last_press_tick;
    int m_remote_digital;
    int m_remote_analog;
    int m_remote_reads; // How many more reads see the remote press
};

#endif // GAMEPAD_INPUT_H_
