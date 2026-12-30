#include "keyboard.h"
#include "text_utils.h"

Keyboard::Keyboard(const ScreenTools &tools)
    : m_ui(tools.ui), m_input(tools.input), m_dialogs(tools.dialogs), m_layout(&g_Layout480), m_keys(tools.ui, tools.dialogs, L"OK"), m_line_view(tools.ui)
{
}

void Keyboard::Configure(const Layout *layout)
{
    m_layout = layout;
    m_keys.Configure(layout);
}

bool Keyboard::Run(const KeyboardRequest &request, std::string &text)
{
    m_text.Load(request.text);
    m_text.MoveToLineEnd();
    m_line_view.Reset();
    m_keys.Reset();
    m_input.WaitForRelease();
    m_input.SetTyping(TYPING_LINE);
    m_dialogs.AnimatePanelOpen(Box());
    Outcome outcome = KEYBOARD_OPEN;
    while (outcome == KEYBOARD_OPEN)
    {
        Draw(request);
        m_input.Read();
        Type(m_input.TypedCharacter(), request.max_length);
        m_keys.MoveSelection(m_input.DigitalButtons());
        MoveCursor();
        outcome = HandleButtons(request.max_length);
    }
    m_input.SetTyping(TYPING_OFF);
    m_input.WaitForRelease();
    m_dialogs.AnimatePanelClose(Box());
    if (outcome == KEYBOARD_CANCELLED)
    {
        return false;
    }
    text = m_text.Text();
    return true;
}

// Title, the text, the keys and the footer
PanelRect Keyboard::Box() const
{
    const int height =
        m_layout->menu_first_item_offset + m_dialogs.MenuItemHeight() + m_keys.Height() + m_layout->menu_item_gap * 4 + m_layout->menu_footer_height;
    const int top = (m_layout->height - height) / 2;
    const PanelRect box = {m_layout->info_left, top, m_layout->info_right, top + height};
    return box;
}

void Keyboard::Draw(const KeyboardRequest &request)
{
    const PanelRect box = Box();
    const int text_top = box.top + m_layout->menu_first_item_offset;
    const PanelRect field = {box.left + m_layout->menu_text_inset, text_top, box.right - m_layout->menu_text_inset, text_top + m_dialogs.MenuItemBarHeight()};

    m_dialogs.BeginPanelFrame();
    m_dialogs.DrawPanel(box, Widen(request.title).c_str(), text_top);
    DrawTextField(request, field);
    m_keys.Draw((box.left + box.right) / 2, text_top + m_dialogs.MenuItemHeight() + m_layout->menu_item_gap * 2);
    m_dialogs.DrawPanelFooter(box, L"X: delete  Y: space  LT/RT: move  Start: OK  B: cancel");
    m_ui.EndFrame();
}

void Keyboard::DrawTextField(const KeyboardRequest &request, const PanelRect &field)
{
    const D3DCOLOR color = m_ui.GetTheme().text_background;
    const std::string &text = m_text.Line(0);
    const std::string shown = request.masked ? std::string(text.size(), '*') : text;
    const POINT place = {field.left + m_layout->key_gap, m_ui.TextYCentered(FONT_TEXT, field.top, field.bottom)};
    const int width = field.right - field.left - 2 * m_layout->key_gap;
    m_ui.Rect((FLOAT)field.left, (FLOAT)field.top, (FLOAT)field.right, (FLOAT)field.bottom, color, color);
    m_line_view.Follow(shown, m_text.CursorColumn(), width);
    m_line_view.DrawLine(shown, place, width);
    m_line_view.DrawCursor(shown, m_text.CursorColumn(), place);
}

// The triggers, which go on while they are held
void Keyboard::MoveCursor()
{
    const int held = m_input.AnalogButton();
    const int step = m_cursor_move.Step((held == XINPUT_GAMEPAD_LEFT_TRIGGER) ? -1 : (held == XINPUT_GAMEPAD_RIGHT_TRIGGER) ? 1 : 0);
    if (step < 0)
    {
        m_text.MoveLeft();
    }
    else if (step > 0)
    {
        m_text.MoveRight();
    }
}

Keyboard::Outcome Keyboard::HandleButtons(size_t max_length)
{
    const int analog = m_input.AnalogButton();
    const bool start = (m_input.DigitalButtons() & XINPUT_GAMEPAD_START) != 0;
    const bool moves_cursor = analog == XINPUT_GAMEPAD_LEFT_TRIGGER || analog == XINPUT_GAMEPAD_RIGHT_TRIGGER;
    if (!start && (analog < 0 || moves_cursor))
    {
        return KEYBOARD_OPEN;
    }
    m_input.WaitForRelease();
    if (start)
    {
        return KEYBOARD_DONE;
    }
    switch (analog)
    {
    case XINPUT_GAMEPAD_A:
        return Type(m_keys.Press(), max_length);
    case XINPUT_GAMEPAD_B:
        return KEYBOARD_CANCELLED;
    case XINPUT_GAMEPAD_X:
        return Type('\b', max_length);
    case XINPUT_GAMEPAD_Y:
        return Type(' ', max_length);
    case XINPUT_GAMEPAD_WHITE:
        m_keys.NextPage();
        return KEYBOARD_OPEN;
    default:
        return KEYBOARD_OPEN;
    }
}

Keyboard::Outcome Keyboard::Type(char character, size_t max_length)
{
    switch (character)
    {
    case 0:
        break;
    case '\n':
        return KEYBOARD_DONE;
    case '\b':
        m_text.DeleteBefore();
        break;
    case TYPED_DELETE_NEXT:
        m_text.DeleteNext();
        break;
    case TYPED_HOME:
        m_text.MoveToLineStart();
        break;
    case TYPED_END:
        m_text.MoveToLineEnd();
        break;
    default:
        if (m_text.Line(0).size() < max_length)
        {
            m_text.Insert(character);
        }
        break;
    }
    return KEYBOARD_OPEN;
}
