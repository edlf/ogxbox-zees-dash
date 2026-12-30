#include "clock_editor.h"
#include "text_utils.h"

// What is after each field, on the way to the next
static const LPCWSTR g_Separators[CLOCK_FIELD_COUNT] = {L" - ", L" - ", L"     ", L" : ", L""};

static std::wstring field_text(const ClockFields &clock, int field)
{
    return Widen(FormatText("%02d", clock.values[field]));
}

ClockEditor::ClockEditor(const ScreenTools &tools) : m_ui(tools.ui), m_input(tools.input), m_dialogs(tools.dialogs), m_layout(&g_Layout480)
{
}

void ClockEditor::Configure(const Layout *layout)
{
    m_layout = layout;
}

bool ClockEditor::Run(ClockFields &clock)
{
    ClockFields edited = clock;
    int selected = CLOCK_HOUR;
    DpadRepeat vertical;
    DpadRepeat horizontal;

    m_input.WaitForRelease();
    m_dialogs.AnimatePanelOpen(Box());
    Outcome outcome = EDITOR_OPEN;
    while (outcome == EDITOR_OPEN)
    {
        Draw(edited, selected);
        m_input.Read();
        const int buttons = m_input.DigitalButtons();
        const int step = vertical.Step((buttons & XINPUT_GAMEPAD_DPAD_UP) ? 1 : (buttons & XINPUT_GAMEPAD_DPAD_DOWN) ? -1 : 0);
        const int move = horizontal.Step((buttons & XINPUT_GAMEPAD_DPAD_LEFT) ? -1 : (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) ? 1 : 0);
        selected = (selected + move + CLOCK_FIELD_COUNT) % CLOCK_FIELD_COUNT;
        if (step != 0)
        {
            StepClockField(edited, (ClockField)selected, step);
        }
        outcome = HandleButtons();
    }
    m_input.WaitForRelease();
    m_dialogs.AnimatePanelClose(Box());
    if (outcome == EDITOR_DONE)
    {
        clock = edited;
    }
    return outcome == EDITOR_DONE;
}

PanelRect ClockEditor::Box() const
{
    const int height = m_layout->menu_first_item_offset + 3 * m_dialogs.MenuItemHeight() + m_layout->menu_footer_height;
    const int top = (m_layout->height - height) / 2;
    const PanelRect box = {m_layout->info_left, top, m_layout->info_right, top + height};
    return box;
}

void ClockEditor::Draw(const ClockFields &clock, int selected)
{
    const PanelRect box = Box();
    const int first_y = box.top + m_layout->menu_first_item_offset;
    const int top = first_y + m_dialogs.MenuItemHeight();
    const int bottom = top + m_dialogs.MenuItemBarHeight();
    const int text_y = m_ui.TextYCentered(FONT_TEXT, top, bottom);
    const int margin = m_layout->key_gap * 2; // Around a field's digits

    m_dialogs.BeginPanelFrame();
    m_dialogs.DrawPanel(box, L"Date and time", first_y);

    int width = 0;
    for (int i = 0; i < CLOCK_FIELD_COUNT; i++)
    {
        width += m_ui.TextWidth(FONT_TEXT, field_text(clock, i).c_str()) + 2 * margin + m_ui.TextWidth(FONT_TEXT, g_Separators[i]);
    }
    int x = (box.left + box.right - width) / 2;
    for (int i = 0; i < CLOCK_FIELD_COUNT; i++)
    {
        const std::wstring text = field_text(clock, i);
        const int right = x + m_ui.TextWidth(FONT_TEXT, text.c_str()) + 2 * margin;
        const D3DCOLOR color = (i == selected) ? m_ui.GetTheme().selection : m_ui.GetTheme().button;
        m_ui.Rect((FLOAT)x, (FLOAT)top, (FLOAT)right, (FLOAT)bottom, color, color);
        m_ui.Text(FONT_TEXT, text.c_str(), x + margin, text_y, (i == selected) ? COLOR_YELLOW : COLOR_WHITE);
        m_ui.Text(FONT_TEXT, g_Separators[i], right, text_y, COLOR_GREY);
        x = right + m_ui.TextWidth(FONT_TEXT, g_Separators[i]);
    }
    m_dialogs.DrawPanelFooter(box, L"Up/Down: change  Left/Right: move  A: set  B: cancel");
    m_ui.EndFrame();
}

ClockEditor::Outcome ClockEditor::HandleButtons()
{
    const int analog = m_input.AnalogButton();
    if (analog == XINPUT_GAMEPAD_A || (m_input.DigitalButtons() & XINPUT_GAMEPAD_START) != 0)
    {
        return EDITOR_DONE;
    }
    const bool cancelled = analog == XINPUT_GAMEPAD_B || (m_input.DigitalButtons() & XINPUT_GAMEPAD_BACK) != 0;
    return cancelled ? EDITOR_CANCELLED : EDITOR_OPEN;
}
