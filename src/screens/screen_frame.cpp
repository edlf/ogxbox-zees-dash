#include "screen_frame.h"
#include "text_fit.h"
#include "text_utils.h"
#include "translation.h"

// 0-255, below the menus' so the background shows through
static const DWORD SCREEN_PANEL_ALPHA = 190;

static std::wstring clock_text()
{
    SYSTEMTIME now;
    GetLocalTime(&now);
    return Widen(FormatText("%04d-%02d-%02d  %02d:%02d", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute));
}

void DrawScreenFrame(Renderer &ui, const Layout &layout, const std::string &title, LPCWSTR hint)
{
    ui.DrawBackground();

    const std::wstring clock = clock_text();
    ui.Text(FONT_TEXT, clock.c_str(), layout.margin_right, layout.title_y, COLOR_GREY, XFONT_RIGHT);

    const int title_width = layout.margin_right - layout.margin_left - ui.TextWidth(FONT_TEXT, clock.c_str()) - layout.menu_text_inset;
    ui.Text(FONT_TEXT, FitText(ui, FONT_TEXT, Widen(Translated(title)), title_width).c_str(), layout.margin_left, layout.title_y, COLOR_WHITE);
    DrawScreenHint(ui, layout, hint);
}

static void draw_fitted(Renderer &ui, const Layout &layout, const std::wstring &text, int y, Color color)
{
    const int width = layout.margin_right - layout.margin_left;
    const Font font = (ui.TextWidth(FONT_TEXT, text.c_str()) > width) ? FONT_SMALL : FONT_TEXT;
    ui.Text(font, FitText(ui, font, text, width).c_str(), layout.margin_left, y, color);
}

void DrawScreenStatus(Renderer &ui, const Layout &layout, const std::string &status, Color color)
{
    draw_fitted(ui, layout, Widen(Translated(status)), layout.status_y, color);
}

void DrawScreenHint(Renderer &ui, const Layout &layout, LPCWSTR hint)
{
    draw_fitted(ui, layout, Translated(hint), layout.hint_y, COLOR_GREY);
}

void DrawScreenPanel(Renderer &ui, const Layout &layout, const PanelRect &box, const std::wstring &title, Color title_color)
{
    const Theme &theme = ui.GetTheme();
    const D3DCOLOR panel = (theme.panel & 0x00FFFFFF) | (SCREEN_PANEL_ALPHA << 24);
    const FLOAT left = (FLOAT)box.left;
    const FLOAT right = (FLOAT)box.right;
    ui.Rect(left, (FLOAT)box.top, right, (FLOAT)box.bottom, panel, panel);
    ui.Outline(left, (FLOAT)box.top, right, (FLOAT)box.bottom, theme.panel_border);

    const std::wstring fitted = FitPath(ui, FONT_TEXT, Translated(title.c_str()), box.right - box.left - 2 * layout.menu_text_inset);
    ui.Text(FONT_TEXT, fitted.c_str(), (box.left + box.right) / 2, box.top + layout.menu_title_offset, title_color, XFONT_CENTER);

    const int title_bottom = box.top + layout.menu_title_offset + ui.FontHeight(FONT_TEXT);
    const FLOAT line_y = (FLOAT)((title_bottom + box.top + layout.menu_first_item_offset) / 2);
    ui.Rect(left + layout.menu_selection_inset, line_y, right - layout.menu_selection_inset, line_y + 1.0f, theme.panel_line, theme.panel_line);
}

void DrawCaptionBands(Renderer &ui, const Layout &layout)
{
    const D3DCOLOR shade = D3DCOLOR_ARGB(150, 0, 0, 0);
    const int padding = layout.menu_item_gap * 2;
    ui.Rect(0.0f, 0.0f, (FLOAT)layout.width, (FLOAT)(layout.title_y + ui.FontHeight(FONT_TEXT) + padding), shade, shade);
    ui.Rect(0.0f, (FLOAT)(layout.hint_y - padding), (FLOAT)layout.width, (FLOAT)layout.height, shade, shade);
}
