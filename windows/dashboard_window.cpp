#include "dashboard_window.h"
#include "dashboard_process.h"
#include <deque>

static const char WINDOW_CLASS[] = "ZeesDash";
static const char WINDOW_TITLE[] = "Zee's Dash";
static const LPARAM KEY_WAS_DOWN = 1 << 30;
static const LPARAM KEY_IS_EXTENDED = 1 << 24;
static const size_t KEY_QUEUE_MAX = 64;

static HWND g_Window = NULL;
static std::deque<XINPUT_DEBUG_KEYSTROKE> g_Keys;
static BYTE g_LastKeyDown = 0;

// 0 if it writes nothing, or something Latin-1 doesn't have
static char character_of(WPARAM key, LPARAM details)
{
    BYTE held[256];
    WCHAR text[4] = L"";
    GetKeyboardState(held);
    const int length = ToUnicode((UINT)key, (details >> 16) & 0xFF, held, text, ARRAYSIZE(text), 0);
    return (length == 1 && text[0] < 0x100) ? (char)text[0] : 0;
}

static void add_key(BYTE key, char character, BYTE flags)
{
    const XINPUT_DEBUG_KEYSTROKE stroke = {key, character, flags};
    if (g_Keys.size() < KEY_QUEUE_MAX)
    {
        g_Keys.push_back(stroke);
    }
}

static void handle_key(UINT message, WPARAM key, LPARAM details)
{
    // The Xbox's keyboard driver calls the numeric keypad's Enter that
    const bool is_keypad_enter = key == VK_RETURN && (details & KEY_IS_EXTENDED) != 0;
    const BYTE xbox_key = is_keypad_enter ? VK_SEPARATOR : (BYTE)key;
    if (message == WM_KEYUP)
    {
        add_key(xbox_key, 0, XINPUT_DEBUG_KEYSTROKE_FLAG_KEYUP);
        return;
    }
    g_LastKeyDown = xbox_key;
    add_key(xbox_key, character_of(key, details), (details & KEY_WAS_DOWN) ? XINPUT_DEBUG_KEYSTROKE_FLAG_REPEAT : 0);
}

static LRESULT CALLBACK handle_message(HWND window, UINT message, WPARAM wide, LPARAM details)
{
    switch (message)
    {
    case WM_KEYDOWN:
    case WM_KEYUP:
        handle_key(message, wide, details);
        return 0;
    case WM_KILLFOCUS:
        // Another window gets to know that it's let go of
        add_key(g_LastKeyDown, 0, XINPUT_DEBUG_KEYSTROKE_FLAG_KEYUP);
        return 0;
    case WM_CLOSE:
        EndDashboard();
        return 0;
    default:
        return DefWindowProcA(window, message, wide, details);
    }
}

HWND OpenDashboardWindow(int width, int height)
{
    WNDCLASSA description = {0};
    description.lpfnWndProc = handle_message;
    description.hInstance = GetModuleHandleA(NULL);
    description.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    description.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    description.lpszClassName = WINDOW_CLASS;
    RegisterClassA(&description);

    RECT area = {0, 0, width, height};
    AdjustWindowRect(&area, WS_OVERLAPPEDWINDOW, FALSE);
    g_Window = CreateWindowA(WINDOW_CLASS,
                             WINDOW_TITLE,
                             WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                             CW_USEDEFAULT,
                             CW_USEDEFAULT,
                             area.right - area.left,
                             area.bottom - area.top,
                             NULL,
                             NULL,
                             description.hInstance,
                             NULL);
    return g_Window;
}

void HandleWindowMessages()
{
    MSG message;
    while (PeekMessageA(&message, NULL, 0, 0, PM_REMOVE))
    {
        DispatchMessageA(&message);
    }
}

bool IsWindowInFront()
{
    return g_Window != NULL && GetForegroundWindow() == g_Window;
}

bool TakeWindowKey(XINPUT_DEBUG_KEYSTROKE &key)
{
    if (g_Keys.empty())
    {
        return false;
    }
    key = g_Keys.front();
    g_Keys.pop_front();
    return true;
}

void TellInWindow(const std::string &message)
{
    MessageBoxA(g_Window, message.c_str(), WINDOW_TITLE, MB_OK | MB_ICONINFORMATION);
}
