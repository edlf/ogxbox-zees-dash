#include "usb_keyboard.h"
#include "array_length.h"

static const DWORD KEY_QUEUE_SIZE = 64;
static const DWORD KEY_REPEAT_DELAY_MS = 400;
static const DWORD KEY_REPEAT_INTERVAL_MS = 50;

// What the driver calls the numeric keypad's Enter
static const BYTE KEYPAD_ENTER = VK_SEPARATOR;

static const KeyButton NO_KEY = {0, 0, -1};

static const KeyButton g_MenuKeys[] = {
    {VK_UP, XINPUT_GAMEPAD_DPAD_UP, -1},
    {VK_DOWN, XINPUT_GAMEPAD_DPAD_DOWN, -1},
    {VK_LEFT, XINPUT_GAMEPAD_DPAD_LEFT, -1},
    {VK_RIGHT, XINPUT_GAMEPAD_DPAD_RIGHT, -1},
    {VK_RETURN, 0, XINPUT_GAMEPAD_A},
    {KEYPAD_ENTER, 0, XINPUT_GAMEPAD_A},
    {VK_ESCAPE, 0, XINPUT_GAMEPAD_B},
    {VK_BACK, 0, XINPUT_GAMEPAD_B},
    {VK_SPACE, 0, XINPUT_GAMEPAD_X},
    {VK_TAB, XINPUT_GAMEPAD_BACK, -1},
    {VK_F1, XINPUT_GAMEPAD_START, -1},
    {VK_APPS, XINPUT_GAMEPAD_START, -1},
    {VK_HOME, KEY_BUTTON_FIRST, -1},
    {VK_END, KEY_BUTTON_LAST, -1},
    {VK_PRIOR, KEY_BUTTON_PAGE_UP, -1},
    {VK_NEXT, KEY_BUTTON_PAGE_DOWN, -1},
    {'A', 0, XINPUT_GAMEPAD_A},
    {'B', 0, XINPUT_GAMEPAD_B},
    {'X', 0, XINPUT_GAMEPAD_X},
    {'Y', 0, XINPUT_GAMEPAD_Y},
    {'I', 0, XINPUT_GAMEPAD_BLACK},
    {'N', 0, XINPUT_GAMEPAD_WHITE},
    {'L', 0, XINPUT_GAMEPAD_LEFT_TRIGGER},
    {'R', 0, XINPUT_GAMEPAD_RIGHT_TRIGGER},
    {'F', XINPUT_GAMEPAD_RIGHT_THUMB, -1},
};

// Enter finishes the line instead of pressing the selected key, and the arrows
// move the cursor in it, like the triggers
static const KeyButton g_LineKeys[] = {
    {VK_LEFT, 0, XINPUT_GAMEPAD_LEFT_TRIGGER},
    {VK_RIGHT, 0, XINPUT_GAMEPAD_RIGHT_TRIGGER},
    {VK_RETURN, XINPUT_GAMEPAD_START, -1},
    {KEYPAD_ENTER, XINPUT_GAMEPAD_START, -1},
    {VK_ESCAPE, 0, XINPUT_GAMEPAD_B},
    {VK_F1, XINPUT_GAMEPAD_START, -1},
};

static const KeyButton g_TextKeys[] = {
    {VK_UP, XINPUT_GAMEPAD_DPAD_UP, -1},
    {VK_DOWN, XINPUT_GAMEPAD_DPAD_DOWN, -1},
    {VK_LEFT, XINPUT_GAMEPAD_DPAD_LEFT, -1},
    {VK_RIGHT, XINPUT_GAMEPAD_DPAD_RIGHT, -1},
    {VK_ESCAPE, 0, XINPUT_GAMEPAD_B},
    {VK_F1, XINPUT_GAMEPAD_START, -1},
    {VK_PRIOR, 0, XINPUT_GAMEPAD_LEFT_TRIGGER},
    {VK_NEXT, 0, XINPUT_GAMEPAD_RIGHT_TRIGGER},
};

static KeyButton find_key(const KeyButton *keys, size_t count, BYTE key)
{
    for (size_t i = 0; i < count; i++)
    {
        if (keys[i].key == key)
        {
            return keys[i];
        }
    }
    return NO_KEY;
}

static KeyButton find_key_in_mode(TypingMode mode, BYTE key)
{
    switch (mode)
    {
    case TYPING_LINE:
        return find_key(g_LineKeys, ArrayLength(g_LineKeys), key);
    case TYPING_TEXT:
        return find_key(g_TextKeys, ArrayLength(g_TextKeys), key);
    default:
        return find_key(g_MenuKeys, ArrayLength(g_MenuKeys), key);
    }
}

static MusicControl music_control_of(char key)
{
    switch (key)
    {
    case 'p':
    case 'P':
        return MUSIC_CONTROL_PAUSE;
    case '.':
        return MUSIC_CONTROL_NEXT_SONG;
    case ',':
        return MUSIC_CONTROL_PREVIOUS_SONG;
    case '>':
        return MUSIC_CONTROL_NEXT_FOLDER;
    case '<':
        return MUSIC_CONTROL_PREVIOUS_FOLDER;
    default:
        return MUSIC_CONTROL_NONE;
    }
}

UsbKeyboard::UsbKeyboard() : m_device(NULL), m_port(0), m_typing(TYPING_OFF), m_held(NO_KEY), m_music_control(MUSIC_CONTROL_NONE), m_typed(0)
{
}

void UsbKeyboard::Start()
{
    XINPUT_DEBUG_KEYQUEUE_PARAMETERS queue;
    queue.dwFlags = XINPUT_DEBUG_KEYQUEUE_FLAG_KEYDOWN | XINPUT_DEBUG_KEYQUEUE_FLAG_KEYREPEAT | XINPUT_DEBUG_KEYQUEUE_FLAG_KEYUP;
    queue.dwQueueSize = KEY_QUEUE_SIZE;
    queue.dwRepeatDelay = KEY_REPEAT_DELAY_MS;
    queue.dwRepeatInterval = KEY_REPEAT_INTERVAL_MS;
    if (XInputDebugInitKeyboardQueue(&queue) == ERROR_SUCCESS)
    {
        OpenPresent();
    }
}

// The library handles one at a time: the first one there is
void UsbKeyboard::OpenPresent()
{
    const DWORD present = XGetDevices(XDEVICE_TYPE_DEBUG_KEYBOARD);
    for (int port = 0; port < XGetPortCount() && m_device == NULL; port++)
    {
        if (present & (1 << port))
        {
            m_device = XInputOpen(XDEVICE_TYPE_DEBUG_KEYBOARD, port, XDEVICE_NO_SLOT, NULL);
            m_port = port;
        }
    }
}

void UsbKeyboard::Close()
{
    XInputClose(m_device);
    m_device = NULL;
    m_held = NO_KEY;
    m_music_control = MUSIC_CONTROL_NONE;
}

void UsbKeyboard::UpdateConnection()
{
    DWORD inserted = 0;
    DWORD removed = 0;
    if (!XGetDeviceChanges(XDEVICE_TYPE_DEBUG_KEYBOARD, &inserted, &removed))
    {
        return;
    }
    if (m_device != NULL && (removed & (1 << m_port)))
    {
        Close();
    }
    OpenPresent();
}

void UsbKeyboard::Update()
{
    m_typed = 0;
    UpdateConnection();
    XINPUT_DEBUG_KEYSTROKE key;
    if (m_device != NULL && XInputDebugGetKeystroke(&key) == ERROR_SUCCESS)
    {
        HandleKey(key);
    }
}

// Keys that aren't one of the driver's characters, 0 if it isn't one
static char special_character_of(TypingMode mode, BYTE key)
{
    const bool writes_lines = (mode == TYPING_TEXT);
    switch (key)
    {
    case VK_RETURN:
    case KEYPAD_ENTER:
        return writes_lines ? '\n' : 0;
    case VK_TAB:
        return writes_lines ? '\t' : 0;
    case VK_HOME:
        return TYPED_HOME;
    case VK_END:
        return TYPED_END;
    case VK_DELETE:
        return TYPED_DELETE_NEXT;
    default:
        return 0;
    }
}

// What the key writes in this mode, 0 if nothing
char UsbKeyboard::CharacterOf(const XINPUT_DEBUG_KEYSTROKE &key) const
{
    if (m_typing == TYPING_OFF)
    {
        return 0;
    }
    const char special = special_character_of(m_typing, key.VirtualKey);
    const bool writes = (key.Ascii >= ' ' && key.Ascii <= '~') || key.Ascii == '\b';
    return (special != 0) ? special : writes ? key.Ascii : 0;
}

void UsbKeyboard::HandleKey(const XINPUT_DEBUG_KEYSTROKE &key)
{
    if (key.Flags & XINPUT_DEBUG_KEYSTROKE_FLAG_KEYUP)
    {
        m_held = (key.VirtualKey == m_held.key) ? NO_KEY : m_held;
        m_music_control = MUSIC_CONTROL_NONE;
        return;
    }
    // Only deleting repeats: a release that got lost would fill the text
    const char character = CharacterOf(key);
    if ((key.Flags & XINPUT_DEBUG_KEYSTROKE_FLAG_REPEAT) != 0 && key.Ascii != '\b' && character != TYPED_DELETE_NEXT)
    {
        return;
    }
    if (character != 0)
    {
        m_typed = character;
        return;
    }
    m_music_control = (m_typing != TYPING_OFF) ? MUSIC_CONTROL_NONE : music_control_of(key.Ascii);
    m_held = find_key_in_mode(m_typing, key.VirtualKey);
}

void UsbKeyboard::SetTyping(TypingMode mode)
{
    m_typing = mode;
}
