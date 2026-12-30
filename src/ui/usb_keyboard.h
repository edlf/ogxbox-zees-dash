#ifndef USB_KEYBOARD_H_
#define USB_KEYBOARD_H_

#include "music_control.h"
#include <xtl.h>

// What a key does as a controller's button, see GamepadInput
struct KeyButton
{
    BYTE key;
    int digital;
    int analog;
};

// Digital buttons only a keyboard has, besides XINPUT_GAMEPAD_DPAD_UP and so on
const int KEY_BUTTON_FIRST = 0x10000; // Home
const int KEY_BUTTON_LAST = 0x20000;  // End
const int KEY_BUTTON_PAGE_UP = 0x40000;
const int KEY_BUTTON_PAGE_DOWN = 0x80000;

enum TypingMode
{
    TYPING_OFF,
    TYPING_LINE, // Enter finishes, and Left and Right are the triggers
    TYPING_TEXT  // Enter and Tab write
};

// "Characters" that come while typing, besides '\b', '\n' and '\t'
const char TYPED_HOME = 1;
const char TYPED_END = 2;
const char TYPED_DELETE_NEXT = 0x7F;

// A USB keyboard, in any port and at any time. Its keys act as a controller's
// buttons; while typing, the ones that write something only write.
class UsbKeyboard
{
  public:
    UsbKeyboard();

    // At startup, once the devices are enumerated
    void Start();
    // Once per read of the controllers: takes the next thing that happened,
    // one at a time, so a quick press is never missed
    void Update();
    void SetTyping(TypingMode mode);
    // A bit for the port it's in, 0 without one
    DWORD Ports() const
    {
        return (m_device != NULL) ? 1 << m_port : 0;
    }

    const KeyButton &Held() const
    {
        return m_held;
    }
    // P, comma, period, and the last two with Shift. Not while typing.
    MusicControl HeldMusicControl() const
    {
        return m_music_control;
    }
    // The character just typed, '\b' to delete one, 0 if none
    char TypedCharacter() const
    {
        return m_typed;
    }

  private:
    void UpdateConnection();
    void OpenPresent();
    void Close();
    void HandleKey(const XINPUT_DEBUG_KEYSTROKE &key);
    char CharacterOf(const XINPUT_DEBUG_KEYSTROKE &key) const;

    HANDLE m_device;
    int m_port;
    TypingMode m_typing;
    KeyButton m_held;
    MusicControl m_music_control;
    char m_typed;
};

#endif // USB_KEYBOARD_H_
