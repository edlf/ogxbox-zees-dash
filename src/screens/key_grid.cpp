#include "key_grid.h"
#include "translation.h"

static const int KEY_COLUMNS = 12;
static const int CHARACTER_ROWS = 4;
static const int PAGE_COUNT = 5;

static const char *const g_Pages[PAGE_COUNT][CHARACTER_ROWS] = {
    {"1234567890-_", "qwertyuiop()", "asdfghjkl'!@", "zxcvbnm.&#$%"},
    {"1234567890-_", "QWERTYUIOP()", "ASDFGHJKL'!@", "ZXCVBNM.&#$%"},
    {"!@#$%^&*()-+", "[]{}<>=~`|\\/", ":;\"',.?_1234", "567890&#$%@!"},
    // Latin-1, like all text here
    {"\xE0\xE1\xE2\xE3\xE4\xE5\xE6\xE7\xE8\xE9\xEA\xEB", // a, ae, c, e
     "\xEC\xED\xEE\xEF\xF0\xF1\xF2\xF3\xF4\xF5\xF6\xF8", // i, eth, n, o
     "\xF9\xFA\xFB\xFC\xFD\xFE\xFF\xDF\xA1\xBF\xAB\xBB", // u, y, thorn, sharp s, ! ? and quotes
     "\xAA\xBA\xB0\xA7\xA3\xA5\xA2\xB5\xB7\xB1\xD7\xF7"}, // ordinals, degree, section, currencies and maths
    {"\xC0\xC1\xC2\xC3\xC4\xC5\xC6\xC7\xC8\xC9\xCA\xCB", // the same as capitals
     "\xCC\xCD\xCE\xCF\xD0\xD1\xD2\xD3\xD4\xD5\xD6\xD8",
     "\xD9\xDA\xDB\xDC\xDD\xDE\xB9\xB2\xB3\xBC\xBD\xBE", // and superscripts, fractions
     "\xAA\xBA\xB0\xA7\xA3\xA5\xA2\xB5\xB7\xB1\xA9\xAE"},
};

// What Shift shows next
static const LPCWSTR g_NextPageLabels[PAGE_COUNT] = {L"ABC", L"#?!", L"\xE0\xE9\xF1", L"\xC0\xC9\xD1", L"abc"};

enum NamedKey
{
    NAMED_KEY_PAGE,
    NAMED_KEY_SPACE,
    NAMED_KEY_DELETE,
    NAMED_KEY_LAST,
    NAMED_KEY_COUNT
};
static const int NAMED_KEY_COLUMNS = KEY_COLUMNS / NAMED_KEY_COUNT; // Each is this wide

KeyGrid::KeyGrid(Renderer &ui, DialogPresenter &dialogs, LPCWSTR last_key)
    : m_ui(ui), m_dialogs(dialogs), m_last_key(last_key), m_layout(&g_Layout480), m_page(0), m_row(1), m_column(0)
{
}

void KeyGrid::Configure(const Layout *layout)
{
    m_layout = layout;
}

void KeyGrid::Reset()
{
    m_page = 0;
    m_row = 1;
    m_column = 0;
}

void KeyGrid::NextPage()
{
    m_page = (m_page + 1) % PAGE_COUNT;
}

// The named keys are several columns wide
void KeyGrid::MoveSelection(int digital_buttons)
{
    const int vertical = m_vertical.Step((digital_buttons & XINPUT_GAMEPAD_DPAD_UP) ? -1 : (digital_buttons & XINPUT_GAMEPAD_DPAD_DOWN) ? 1 : 0);
    const int horizontal = m_horizontal.Step((digital_buttons & XINPUT_GAMEPAD_DPAD_LEFT) ? -1 : (digital_buttons & XINPUT_GAMEPAD_DPAD_RIGHT) ? 1 : 0);
    const int rows = CHARACTER_ROWS + 1;
    m_row = (m_row + vertical + rows) % rows;
    const int step = (m_row == CHARACTER_ROWS) ? NAMED_KEY_COLUMNS : 1;
    m_column = (m_column + horizontal * step + KEY_COLUMNS) % KEY_COLUMNS;
}

char KeyGrid::Press()
{
    if (m_row < CHARACTER_ROWS)
    {
        return g_Pages[m_page][m_row][m_column];
    }
    switch (m_column / NAMED_KEY_COLUMNS)
    {
    case NAMED_KEY_PAGE:
        NextPage();
        return 0;
    case NAMED_KEY_SPACE:
        return ' ';
    case NAMED_KEY_DELETE:
        return '\b';
    default:
        return '\n';
    }
}

int KeyGrid::Height() const
{
    return (CHARACTER_ROWS + 1) * m_dialogs.MenuItemHeight();
}

// From the grid's own top left corner
PanelRect KeyGrid::PlaceKey(int row, int column, int columns_wide) const
{
    const int pitch = m_layout->key_width + m_layout->key_gap;
    const int left = column * pitch;
    const int top = row * m_dialogs.MenuItemHeight();
    const PanelRect key = {left, top, left + columns_wide * pitch - m_layout->key_gap, top + m_dialogs.MenuItemBarHeight()};
    return key;
}

static PanelRect moved(const PanelRect &rect, int x, int y)
{
    const PanelRect result = {rect.left + x, rect.top + y, rect.right + x, rect.bottom + y};
    return result;
}

void KeyGrid::Draw(int center, int top)
{
    const LPCWSTR named_keys[NAMED_KEY_COUNT] = {g_NextPageLabels[m_page], L"Space", L"Delete", m_last_key};
    const int left = center - PlaceKey(0, 0, KEY_COLUMNS).right / 2;
    for (int row = 0; row < CHARACTER_ROWS; row++)
    {
        for (int column = 0; column < KEY_COLUMNS; column++)
        {
            const wchar_t label[2] = {(wchar_t)(unsigned char)g_Pages[m_page][row][column], L'\0'};
            DrawKey(label, moved(PlaceKey(row, column, 1), left, top), m_row == row && m_column == column);
        }
    }
    for (int key = 0; key < NAMED_KEY_COUNT; key++)
    {
        const bool selected = (m_row == CHARACTER_ROWS && m_column / NAMED_KEY_COLUMNS == key);
        DrawKey(Translated(named_keys[key]).c_str(), moved(PlaceKey(CHARACTER_ROWS, key * NAMED_KEY_COLUMNS, NAMED_KEY_COLUMNS), left, top), selected);
    }
}

void KeyGrid::DrawKey(LPCWSTR label, const PanelRect &key, bool selected)
{
    const D3DCOLOR color = selected ? m_ui.GetTheme().selection : m_ui.GetTheme().button;
    m_ui.Rect((FLOAT)key.left, (FLOAT)key.top, (FLOAT)key.right, (FLOAT)key.bottom, color, color);
    const int text_y = m_ui.TextYCentered(FONT_TEXT, key.top, key.bottom);
    m_ui.Text(FONT_TEXT, label, (key.left + key.right) / 2, text_y, selected ? COLOR_YELLOW : COLOR_WHITE, XFONT_CENTER);
}
