#include "line_view.h"
#include "text_fit.h"
#include "text_utils.h"

static const size_t COLUMNS_MAX = 400; // More never fit, and measuring them takes long
static const size_t SCROLL_COLUMNS = 8;
static const DWORD CURSOR_BLINK_MS = 500;

// Room after the cursor, so what is cut there never hides it
static const wchar_t CURSOR_MARGIN[] = L"...W";

// Tabs as spaces, and nothing the font has no letters for
static std::wstring readable(const std::string &text)
{
    std::string shown;
    for (size_t i = 0; i < text.size(); i++)
    {
        const bool is_control = (unsigned char)text[i] < ' ';
        shown += (text[i] == '\t') ? "    " : is_control ? " " : std::string(1, text[i]);
    }
    return Widen(shown);
}

LineView::LineView(Renderer &ui) : m_ui(ui), m_first_column(0)
{
}

void LineView::Reset()
{
    m_first_column = 0;
}

int LineView::WidthBefore(const std::string &line, size_t column) const
{
    return m_ui.TextWidth(FONT_TEXT, readable(line.substr(m_first_column, column - m_first_column)).c_str());
}

void LineView::Follow(const std::string &line, size_t cursor, int width)
{
    const int usable_width = width - m_ui.TextWidth(FONT_TEXT, CURSOR_MARGIN);
    if (cursor < m_first_column)
    {
        m_first_column = (cursor > SCROLL_COLUMNS) ? cursor - SCROLL_COLUMNS : 0;
    }
    if (cursor > m_first_column + COLUMNS_MAX)
    {
        m_first_column = cursor - COLUMNS_MAX;
    }
    while (m_first_column < cursor && WidthBefore(line, cursor) > usable_width)
    {
        const size_t left = cursor - m_first_column;
        m_first_column += (left < SCROLL_COLUMNS) ? left : SCROLL_COLUMNS;
    }
}

void LineView::DrawLine(const std::string &line, const POINT &place, int width) const
{
    if (m_first_column < line.size())
    {
        const std::wstring shown = readable(line.substr(m_first_column, COLUMNS_MAX));
        m_ui.Text(FONT_TEXT, FitText(m_ui, FONT_TEXT, shown, width).c_str(), place.x, place.y, COLOR_LIGHT_GREY);
    }
}

void LineView::DrawCursor(const std::string &line, size_t cursor, const POINT &place) const
{
    if (GetTickCount() / CURSOR_BLINK_MS % 2 != 0)
    {
        return;
    }
    const FLOAT x = (FLOAT)(place.x + WidthBefore(line, cursor));
    const D3DCOLOR color = D3DCOLOR_XRGB(255, 255, 255);
    m_ui.Rect(x, (FLOAT)place.y, x + 2.0f, (FLOAT)(place.y + m_ui.FontHeight(FONT_TEXT)), color, color);
}
