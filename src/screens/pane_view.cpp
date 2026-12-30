#include "pane_view.h"
#include "screen_frame.h"
#include "text_fit.h"
#include "text_utils.h"
#include "translation.h"

PanelRect PaneView::WholeBox() const
{
    const PanelRect box = {m_layout.margin_left, m_layout.panel_top, m_layout.margin_right, m_layout.panel_bottom};
    return box;
}

PanelRect PaneView::HalfBox(int pane) const
{
    const int width = (m_layout.margin_right - m_layout.margin_left - m_layout.panel_gap) / 2;
    const int left = m_layout.margin_left + pane * (width + m_layout.panel_gap);
    const PanelRect box = {left, m_layout.panel_top, left + width, m_layout.panel_bottom};
    return box;
}

ListArea PaneView::Rows(const PanelRect &box) const
{
    ListArea area;
    area.scroll_width = m_layout.menu_selection_inset / 2;
    area.left = box.left + m_layout.menu_selection_inset / 2;
    area.right = box.right - m_layout.menu_selection_inset / 2;
    area.top = box.top + m_layout.menu_first_item_offset;
    area.row_height = m_layout.file_row_height;
    area.bar_height = m_layout.file_row_height;
    area.visible = (box.bottom - m_layout.menu_selection_inset / 2 - area.top) / area.row_height;
    return area;
}

std::string PaneView::DescribeEntries(const EntryPane &pane)
{
    const int count = (int)pane.Entries().size();
    const int marked = (int)pane.MarkedCount();
    unsigned long long size = 0;
    for (int i = 0; i < count; i++)
    {
        size += (pane.IsMarked(i) && !pane.Entries()[i].is_folder) ? pane.Entries()[i].size : 0;
    }
    return (marked > 0) ? FormatText(Translated("%d of %d marked, files %s"), marked, count, FormatSize(size).c_str())
                        : FormatText(Translated("%d items"), count);
}

void PaneView::DrawHalf(const EntryPane &pane, int index, bool active) const
{
    Draw(pane, HalfBox(index), active);
}

void PaneView::DrawWhole(const EntryPane &pane) const
{
    Draw(pane, WholeBox(), true);
}

void PaneView::Draw(const EntryPane &pane, const PanelRect &box, bool active) const
{
    const ListArea area = Rows(box);
    const bool is_whole = box.right - box.left == m_layout.margin_right - m_layout.margin_left;
    DrawScreenPanel(m_ui, m_layout, box, Widen(pane.Place()), active ? COLOR_YELLOW : COLOR_GREY);
    if (active)
    {
        pane.List().DrawBar(m_ui, area, m_ui.GetTheme().selection);
    }
    for (int i = pane.List().FirstVisible(); i < pane.List().EndVisible(area); i++)
    {
        const PaneRow row = {i, active && i == pane.List().Selected(), is_whole && pane.Entries()[i].modified.dwHighDateTime != 0};
        DrawRow(pane, row, area);
    }
    pane.List().DrawScrollBar(m_ui, area);
}

void PaneView::DrawRow(const EntryPane &pane, const PaneRow &row, const ListArea &area) const
{
    const FileEntry &file = pane.Entries()[row.entry];
    const bool is_drive = pane.ShowsDrives();
    const int top = ListView::RowTop(area, row.entry - pane.List().FirstVisible());
    const int text_y = m_ui.TextYCentered(FONT_TEXT, top, top + area.bar_height);
    const int left = area.left + m_layout.menu_selection_inset;
    const int right = area.right - m_layout.menu_selection_inset;
    const bool has_size = !file.is_folder || (is_drive && file.size > 0);
    const std::wstring size = has_size ? Widen(FormatSize(file.size)) : L"";
    // Every file's name has the same room, a drive's what its size leaves
    const int size_width = is_drive ? m_ui.TextWidth(FONT_TEXT, size.c_str()) + m_layout.menu_selection_inset : m_layout.file_size_width;
    const int name_width = right - left - (has_size || row.has_date ? size_width : 0) - (row.has_date ? DateWidth() : 0);
    const Color color = pane.IsMarked(row.entry) ? COLOR_GREEN : row.is_selected ? COLOR_YELLOW : file.is_folder ? COLOR_WHITE : COLOR_LIGHT_GREY;

    m_ui.Text(FONT_TEXT, FitText(m_ui, FONT_TEXT, Widen(pane.RowName(row.entry)), name_width).c_str(), left, text_y, color);
    m_ui.Text(FONT_TEXT, size.c_str(), right, text_y, COLOR_GREY, XFONT_RIGHT);
    if (row.has_date)
    {
        m_ui.Text(FONT_TEXT, Widen(FormatFileTime(file.modified)).c_str(), right - size_width - DateWidth(), text_y, COLOR_GREY);
    }
}

int PaneView::DateWidth() const
{
    return m_ui.TextWidth(FONT_TEXT, L"0000-00-00 00:00") + m_layout.menu_selection_inset;
}
