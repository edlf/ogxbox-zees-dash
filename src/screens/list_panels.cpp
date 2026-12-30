#include "list_panels.h"
#include "text_fit.h"
#include "text_utils.h"
#include "translation.h"

PanelRect ListPanelBox(const Layout &layout)
{
    const PanelRect box = {layout.margin_left, layout.panel_top, layout.home_menu_right, layout.panel_bottom};
    return box;
}

PanelRect DetailPanelBox(const Layout &layout)
{
    const PanelRect box = {layout.home_menu_right + layout.panel_gap, layout.panel_top, layout.margin_right, layout.panel_bottom};
    return box;
}

ListArea ListPanelArea(const Renderer &ui, const Layout &layout)
{
    ListArea area;
    area.scroll_width = layout.menu_selection_inset / 2;
    area.left = layout.margin_left + layout.menu_selection_inset;
    area.right = layout.home_menu_right - layout.menu_selection_inset;
    area.top = layout.panel_top + layout.menu_first_item_offset;
    area.bar_height = ui.TextBoxHeight(FONT_TEXT, layout.menu_item_padding);
    area.row_height = area.bar_height + layout.menu_item_gap;
    area.visible = (layout.panel_bottom - layout.menu_selection_inset - area.top) / area.row_height;
    return area;
}

int DetailPanelTop(const Layout &layout)
{
    return layout.panel_top + layout.menu_first_item_offset;
}

void DrawListRow(Renderer &ui, const Layout &layout, int slot, const std::string &text, const wchar_t *mark, Color color)
{
    const ListArea area = ListPanelArea(ui, layout);
    const int top = ListView::RowTop(area, slot);
    const int text_y = ui.TextYCentered(FONT_TEXT, top, top + area.bar_height);
    const int left = layout.margin_left + layout.menu_text_inset;
    const int width = area.right - 2 * layout.menu_selection_inset - left;
    ui.Text(FONT_TEXT, FitText(ui, FONT_TEXT, Widen(text), width).c_str(), left, text_y, color);
    ui.Text(FONT_TEXT, mark, area.right - layout.menu_selection_inset, text_y, color, XFONT_RIGHT);
}

void DrawEmptyList(Renderer &ui, const Layout &layout)
{
    DrawListRow(ui, layout, 0, Translated("(empty)"), L"", COLOR_GREY);
}

int DrawDetailPicture(Renderer &ui, const Layout &layout, const Image &picture)
{
    const PanelRect box = DetailPanelBox(layout);
    if (picture.IsEmpty())
    {
        return DetailPanelTop(layout);
    }
    const int size = layout.home_image_size;
    const FLOAT left = (FLOAT)((box.left + box.right - size) / 2);
    const FLOAT top = (FLOAT)(DetailPanelTop(layout) + layout.menu_item_padding);
    ui.DrawImage(picture, left, top, left + size, top + size);
    ui.Outline(left - 1.0f, top - 1.0f, left + size + 1.0f, top + size + 1.0f, ui.GetTheme().panel_line);
    return (int)top + size + layout.dialog_padding;
}

static int detail_width(const Layout &layout)
{
    const PanelRect box = DetailPanelBox(layout);
    return box.right - box.left - 2 * layout.menu_selection_inset;
}

void DrawDetailText(Renderer &ui, const Layout &layout, const std::string &text, int top, Color color)
{
    const std::wstring fitted = FitText(ui, FONT_TEXT, Widen(text), detail_width(layout));
    ui.Text(FONT_TEXT, fitted.c_str(), DetailPanelBox(layout).left + layout.menu_selection_inset, top, color);
}

void DrawDetailLine(Renderer &ui, const Layout &layout, const std::string &text, int top, Color color)
{
    const std::wstring fitted = FitPath(ui, FONT_TEXT, Widen(text), detail_width(layout));
    ui.Text(FONT_TEXT, fitted.c_str(), DetailPanelBox(layout).left + layout.menu_selection_inset, top, color);
}
