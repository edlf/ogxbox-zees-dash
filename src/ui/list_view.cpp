#include "list_view.h"
#include "selection_slide.h"

ListView::ListView() : m_count(0), m_selected(0), m_first_visible(0), m_placed(false), m_bar_y(0.0f), m_bar_tick(0)
{
}

void ListView::Reset(int count, int selected)
{
    m_count = count;
    m_selected = (selected >= count) ? count - 1 : selected;
    m_selected = (m_selected < 0) ? 0 : m_selected;
    m_first_visible = 0;
    m_placed = false;
}

int ListView::EndVisible(const ListArea &area) const
{
    const int end = m_first_visible + area.visible;
    return (end < m_count) ? end : m_count;
}

void ListView::MoveBy(int rows)
{
    const int target = m_selected + rows;
    m_selected = (target < 0) ? 0 : (target >= m_count) ? m_count - 1 : target;
    m_selected = (m_selected < 0) ? 0 : m_selected;
}

bool ListView::HandleDirections(int digital_buttons, const ListArea &area)
{
    const int vertical = m_vertical.Step((digital_buttons & XINPUT_GAMEPAD_DPAD_UP) ? -1 : (digital_buttons & XINPUT_GAMEPAD_DPAD_DOWN) ? 1 : 0);
    const bool page_up = (digital_buttons & (XINPUT_GAMEPAD_DPAD_LEFT | KEY_BUTTON_PAGE_UP)) != 0;
    const bool page_down = (digital_buttons & (XINPUT_GAMEPAD_DPAD_RIGHT | KEY_BUTTON_PAGE_DOWN)) != 0;
    const int page = m_page.Step(page_up ? -1 : page_down ? 1 : 0);
    const int before = m_selected;
    if (vertical != 0 && m_count > 0)
    {
        m_selected = (m_selected + vertical + m_count) % m_count;
    }
    else if (page != 0)
    {
        MoveBy(page * area.visible);
    }
    else if (digital_buttons & (KEY_BUTTON_FIRST | KEY_BUTTON_LAST))
    {
        MoveBy((digital_buttons & KEY_BUTTON_FIRST) ? -m_count : m_count);
    }
    return m_selected != before;
}

// Scrolls as little as possible, and slides the bar
void ListView::Prepare(const ListArea &area)
{
    if (m_selected < m_first_visible)
    {
        m_first_visible = m_selected;
    }
    if (m_selected >= m_first_visible + area.visible)
    {
        m_first_visible = m_selected - area.visible + 1;
    }

    const FLOAT target = (FLOAT)RowTop(area, m_selected - m_first_visible);
    if (!m_placed)
    {
        m_bar_y = target;
        m_bar_tick = 0;
        m_placed = true;
        return;
    }
    SlideTowards(m_bar_y, target, m_bar_tick);
}

static int scroll_gap(const ListArea &area)
{
    return (area.scroll_width + 1) / 2;
}

void ListView::DrawBar(Renderer &ui, const ListArea &area, D3DCOLOR color) const
{
    if (m_count > 0)
    {
        const FLOAT top = (FLOAT)(int)(m_bar_y + 0.5f);
        const int right = (m_count > area.visible) ? area.right - area.scroll_width - scroll_gap(area) : area.right;
        ui.Rect((FLOAT)area.left, top, (FLOAT)right, top + area.bar_height, color, color);
    }
}

void ListView::DrawScrollBar(Renderer &ui, const ListArea &area) const
{
    if (m_count <= area.visible)
    {
        return;
    }
    const Theme &theme = ui.GetTheme();
    const int width = area.scroll_width;
    const int track = area.visible * area.row_height;
    const int thumb = (track * area.visible / m_count > width) ? track * area.visible / m_count : width;
    const int thumb_top = area.top + (track - thumb) * m_first_visible / (m_count - area.visible);
    ui.Rect((FLOAT)(area.right - width), (FLOAT)area.top, (FLOAT)area.right, (FLOAT)(area.top + track), theme.button, theme.button);
    ui.Rect((FLOAT)(area.right - width), (FLOAT)thumb_top, (FLOAT)area.right, (FLOAT)(thumb_top + thumb), theme.panel_border, theme.panel_border);
}
