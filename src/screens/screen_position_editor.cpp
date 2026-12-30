#include "screen_position_editor.h"
#include "screen_frame.h"
#include "text_utils.h"
#include "translation.h"

ScreenPositionEditor::ScreenPositionEditor(const ScreenTools &tools)
    : m_ui(tools.ui), m_input(tools.input), m_layout(&g_Layout480), m_placement(FULL_SCREEN), m_changes_size(false)
{
}

void ScreenPositionEditor::Configure(const Layout *layout)
{
    m_layout = layout;
}

void ScreenPositionEditor::Run(DashPreferences &preferences)
{
    m_placement = preferences.screen;
    m_changes_size = false;
    bool open = true;
    m_input.WaitForRelease();
    while (open)
    {
        m_ui.SetPlacement(m_placement);
        Draw();
        m_input.Read();
        HandleDpad();
        switch (m_input.AnalogButton())
        {
        case XINPUT_GAMEPAD_A:
            preferences.screen = m_placement;
            open = false;
            break;
        case XINPUT_GAMEPAD_B:
            open = false;
            break;
        case XINPUT_GAMEPAD_X:
            m_changes_size = !m_changes_size;
            break;
        case XINPUT_GAMEPAD_Y:
            m_placement = FULL_SCREEN;
            break;
        default:
            break;
        }
    }
    m_ui.SetPlacement(preferences.screen);
    m_input.WaitForRelease();
}

void ScreenPositionEditor::HandleDpad()
{
    const int buttons = m_input.DigitalButtons();
    const int right = m_horizontal.Step((buttons & XINPUT_GAMEPAD_DPAD_LEFT) ? -1 : (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) ? 1 : 0);
    const int down = m_vertical.Step((buttons & XINPUT_GAMEPAD_DPAD_UP) ? -1 : (buttons & XINPUT_GAMEPAD_DPAD_DOWN) ? 1 : 0);
    if (m_changes_size)
    {
        m_placement.width += right;
        m_placement.height -= down;
    }
    else
    {
        m_placement.x += right;
        m_placement.y += down;
    }
    m_placement = ClampPlacement(m_placement);
}

void ScreenPositionEditor::Draw()
{
    static const wchar_t MOVE_HELP[] = L"D-pad: move   X: size   Y: reset   A: save   B: cancel";
    static const wchar_t SIZE_HELP[] = L"D-pad: size   X: move   Y: reset   A: save   B: cancel";
    const FLOAT side = (FLOAT)(m_layout->margin_left / 2);
    const FLOAT top = (FLOAT)(m_layout->title_y / 2);
    const int center = m_layout->width / 2;
    const int middle = m_layout->height / 2;
    const std::wstring size = Widen(Translated("Size") + FormatText(": %d%% x %d%%", m_placement.width, m_placement.height));
    m_ui.BeginFrame();
    DrawScreenFrame(m_ui, *m_layout, "Screen position and size", m_changes_size ? SIZE_HELP : MOVE_HELP);
    m_ui.Outline(side, top, m_layout->width - side, m_layout->height - top, m_ui.GetTheme().selection);
    m_ui.Text(FONT_TEXT, Translated(L"Move or shrink the picture until the whole frame can be seen.").c_str(), center, middle, COLOR_WHITE, XFONT_CENTER);
    m_ui.Text(FONT_TEXT, size.c_str(), center, middle + 2 * m_ui.FontHeight(FONT_TEXT), m_changes_size ? COLOR_WHITE : COLOR_GREY, XFONT_CENTER);
    m_ui.EndFrame();
}
