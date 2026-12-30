#include "system_info_screen.h"
#include "screen_frame.h"
#include "text_fit.h"
#include "text_utils.h"
#include "translation.h"

static const DWORD READ_INTERVAL_MS = 3000;

SystemInfoScreen::SystemInfoScreen(const SystemInfoParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_layout(&g_Layout480),
      m_pages(InfoSources{parts.tools.ui, parts.tools.input, parts.drives, parts.network}), m_index(0), m_read_tick(0), m_open(false)
{
}

void SystemInfoScreen::Configure(const Layout *layout)
{
    m_layout = layout;
}

void SystemInfoScreen::Run()
{
    m_pages.Prepare();
    m_index = 0;
    StepPage(0);
    m_open = true;
    m_input.WaitForRelease();
    while (m_open)
    {
        if (GetTickCount() - m_read_tick >= READ_INTERVAL_MS)
        {
            ReadPage();
        }
        m_list.Prepare(RowsArea());
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
    }
    m_input.WaitForRelease();
}

void SystemInfoScreen::ReadPage()
{
    m_page = m_pages.Read(m_index);
    m_read_tick = GetTickCount();
    // Drives can have come or gone
    if ((int)m_page.lines.size() != m_list.Count())
    {
        m_list.Reset((int)m_page.lines.size(), m_list.Selected());
    }
}

void SystemInfoScreen::StepPage(int step)
{
    m_index = (m_index + step + m_pages.Count()) % m_pages.Count();
    m_list.Reset(0, 0);
    ReadPage();
}

void SystemInfoScreen::HandleButtons()
{
    const int analog = m_input.AnalogButton();
    const bool back = (m_input.DigitalButtons() & XINPUT_GAMEPAD_BACK) != 0;
    if (analog < 0 && !back)
    {
        m_list.HandleDirections(m_input.DigitalButtons(), RowsArea());
        return;
    }
    m_input.WaitForRelease();
    if (back || analog == XINPUT_GAMEPAD_B)
    {
        m_open = false;
    }
    else if (analog == XINPUT_GAMEPAD_LEFT_TRIGGER)
    {
        StepPage(-1);
    }
    else if (analog == XINPUT_GAMEPAD_RIGHT_TRIGGER || analog == XINPUT_GAMEPAD_A)
    {
        StepPage(1);
    }
}

ListArea SystemInfoScreen::RowsArea() const
{
    ListArea area;
    area.scroll_width = m_layout->menu_selection_inset / 2;
    area.left = m_layout->margin_left + m_layout->menu_selection_inset;
    area.right = m_layout->margin_right - m_layout->menu_selection_inset;
    area.top = m_layout->panel_top + m_layout->menu_first_item_offset;
    area.row_height = m_layout->dialog_line_height + m_layout->menu_item_gap;
    area.bar_height = m_layout->dialog_line_height;
    area.visible = (m_layout->panel_bottom - m_layout->menu_selection_inset - area.top) / area.row_height;
    return area;
}

void SystemInfoScreen::Draw()
{
    const PanelRect box = {m_layout->margin_left, m_layout->panel_top, m_layout->margin_right, m_layout->panel_bottom};
    const ListArea area = RowsArea();
    DrawScreenFrame(m_ui, *m_layout, "System information", L"LT/RT: other page   B: back");
    DrawScreenPanel(m_ui, *m_layout, box, Widen(m_page.title), COLOR_WHITE);
    m_list.DrawBar(m_ui, area, m_ui.GetTheme().selection);
    for (int i = m_list.FirstVisible(); i < m_list.EndVisible(area); i++)
    {
        DrawLine(m_page.lines[i], ListView::RowTop(area, i - m_list.FirstVisible()));
    }
    m_list.DrawScrollBar(m_ui, area);
    const std::string position = FormatText(Translated("Page %d of %d"), m_index + 1, m_pages.Count());
    DrawScreenStatus(m_ui, *m_layout, position);
}

void SystemInfoScreen::DrawLine(const InfoLine &line, int top)
{
    const ListArea area = RowsArea();
    const int text_y = m_ui.TextYCentered(FONT_TEXT, top, top + area.bar_height);
    const int value_left = m_layout->margin_left + m_layout->info_value_offset;
    const int width = area.right - m_layout->menu_selection_inset - value_left;
    m_ui.Text(FONT_TEXT, Widen(line.label).c_str(), area.left + m_layout->menu_selection_inset, text_y, COLOR_LIGHT_GREY);
    m_ui.Text(FONT_TEXT, FitText(m_ui, FONT_TEXT, Widen(line.value), width).c_str(), value_left, text_y, line.color);
}
