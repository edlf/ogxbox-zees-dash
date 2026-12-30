#include "text_editor.h"
#include "array_length.h"
#include "file_names.h"
#include "files.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "text_utils.h"
#include "translation.h"

static const size_t TEXT_FILE_MAX_SIZE = 512 * 1024;

TextEditor::TextEditor(const FileManagerParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_keyboard(parts.keyboard),
      m_layout(&g_Layout480), m_keys(parts.tools.ui, parts.tools.dialogs, L"Enter"), m_is_new(false), m_read_only(false), m_shows_keys(false), m_first_line(0),
      m_line_view(parts.tools.ui), m_open(false)
{
}

void TextEditor::Configure(const Layout *layout)
{
    m_layout = layout;
    m_keys.Configure(layout);
}

bool TextEditor::IsText(const std::string &path)
{
    static const char *const types[] = {"txt", "json", "xml", "ini", "nfo", "cfg", "lst", "log", "md", "csv", "htm", "html", "m3u", "bat", "diz"};
    const std::string extension = ExtensionOf(path);
    for (int i = 0; i < (int)ArrayLength(types); i++)
    {
        if (extension == types[i])
        {
            return true;
        }
    }
    return false;
}

bool TextEditor::Open(const std::string &path)
{
    std::string text;
    if (!ReadTextFile(path, TEXT_FILE_MAX_SIZE, text))
    {
        m_dialogs.TellError(Say("%1 can't be read, or is larger than 512 KB.", ShownPath(path)));
        return false;
    }
    Load(path, text);
    return true;
}

void TextEditor::OpenNew(const std::string &folder)
{
    Load(JoinPath(folder, "New.txt"), "");
    m_is_new = true;
}

void TextEditor::Load(const std::string &path, const std::string &text)
{
    m_document.Load(text);
    m_path = path;
    m_is_new = false;
    m_read_only = path[0] == 'D';
    m_shows_keys = false;
    m_first_line = 0;
    m_line_view.Reset();
}

void TextEditor::Run()
{
    m_open = true;
    m_keys.Reset();
    m_input.WaitForRelease();
    while (m_open)
    {
        // Menus and questions turn it off
        m_input.SetTyping(TYPING_TEXT);
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleKeyboard();
        HandleButtons();
    }
    m_document = TextDocument(); // A long text takes some MB
    m_input.SetTyping(TYPING_OFF);
    m_input.WaitForRelease();
}

void TextEditor::HandleKeyboard()
{
    const char typed = m_input.TypedCharacter();
    if (typed == 0)
    {
        return;
    }
    m_shows_keys = false;
    switch (typed)
    {
    case TYPED_HOME:
        m_document.MoveToLineStart();
        break;
    case TYPED_END:
        m_document.MoveToLineEnd();
        break;
    default:
        Type(typed);
        break;
    }
}

void TextEditor::Type(char character)
{
    if (m_read_only || character == 0)
    {
        return;
    }
    switch (character)
    {
    case '\b':
        m_document.DeleteBefore();
        break;
    case TYPED_DELETE_NEXT:
        m_document.DeleteNext();
        break;
    case '\n':
        m_document.BreakLine();
        break;
    default:
        m_document.Insert(character);
        break;
    }
}

void TextEditor::HandleButtons()
{
    const int buttons = m_input.DigitalButtons();
    if (m_shows_keys)
    {
        m_keys.MoveSelection(buttons);
    }
    else
    {
        const int horizontal = m_horizontal.Step((buttons & XINPUT_GAMEPAD_DPAD_LEFT) ? -1 : (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) ? 1 : 0);
        m_document.MoveLines(m_vertical.Step((buttons & XINPUT_GAMEPAD_DPAD_UP) ? -1 : (buttons & XINPUT_GAMEPAD_DPAD_DOWN) ? 1 : 0));
        if (horizontal != 0)
        {
            horizontal < 0 ? m_document.MoveLeft() : m_document.MoveRight();
        }
    }

    const int analog = m_input.AnalogButton();
    if (analog < 0 && (buttons & (XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_BACK)) == 0)
    {
        return;
    }
    m_input.WaitForRelease();
    if (buttons & XINPUT_GAMEPAD_START)
    {
        ShowMenu();
    }
    else if (buttons & XINPUT_GAMEPAD_BACK)
    {
        Close();
    }
    else if (analog == XINPUT_GAMEPAD_WHITE)
    {
        m_shows_keys = !m_shows_keys && !m_read_only;
    }
    else if (analog == XINPUT_GAMEPAD_X || analog == XINPUT_GAMEPAD_Y)
    {
        Type(analog == XINPUT_GAMEPAD_X ? '\b' : '\n');
    }
    else if (m_shows_keys)
    {
        HandleKeyGridButton(analog);
    }
    else
    {
        HandleCursorButton(analog);
    }
}

void TextEditor::HandleKeyGridButton(int analog)
{
    switch (analog)
    {
    case XINPUT_GAMEPAD_A:
        Type(m_keys.Press());
        break;
    case XINPUT_GAMEPAD_B:
        m_shows_keys = false;
        break;
    case XINPUT_GAMEPAD_LEFT_TRIGGER:
        m_document.MoveLeft();
        break;
    case XINPUT_GAMEPAD_RIGHT_TRIGGER:
        m_document.MoveRight();
        break;
    default:
        break;
    }
}

void TextEditor::HandleCursorButton(int analog)
{
    const int page = CurrentView().visible_lines - 1;
    switch (analog)
    {
    case XINPUT_GAMEPAD_A:
        m_shows_keys = !m_read_only;
        break;
    case XINPUT_GAMEPAD_B:
        Close();
        break;
    case XINPUT_GAMEPAD_LEFT_TRIGGER:
        m_document.MoveLines(-page);
        break;
    case XINPUT_GAMEPAD_RIGHT_TRIGGER:
        m_document.MoveLines(page);
        break;
    default:
        break;
    }
}

enum EditorMenuItem
{
    EDITOR_MENU_SAVE,
    EDITOR_MENU_SAVE_AS,
    EDITOR_MENU_LINE_START,
    EDITOR_MENU_LINE_END,
    EDITOR_MENU_TEXT_START,
    EDITOR_MENU_TEXT_END,
    EDITOR_MENU_CLOSE,
    EDITOR_MENU_COUNT
};

void TextEditor::ShowMenu()
{
    static const LPCWSTR labels[EDITOR_MENU_COUNT] = {
        L"Save",
        L"Save as...",
        L"Go to the line's start",
        L"Go to the line's end",
        L"Go to the first line",
        L"Go to the last line",
        L"Close",
    };
    const bool enabled[EDITOR_MENU_COUNT] = {!m_read_only, !m_read_only, true, true, true, true, true};
    const MenuRequest menu = {L"Text editor", labels, enabled, EDITOR_MENU_COUNT, m_read_only ? EDITOR_MENU_LINE_START : 0, MENU_FOOTER_TOP_LEVEL, NULL};
    const int line_count = (int)m_document.LineCount();
    m_input.SetTyping(TYPING_OFF);
    switch (m_menus.Run(menu))
    {
    case EDITOR_MENU_SAVE:
        Save();
        break;
    case EDITOR_MENU_SAVE_AS:
        SaveAs();
        break;
    case EDITOR_MENU_LINE_START:
        m_document.MoveToLineStart();
        break;
    case EDITOR_MENU_LINE_END:
        m_document.MoveToLineEnd();
        break;
    case EDITOR_MENU_TEXT_START:
        m_document.MoveLines(-line_count);
        break;
    case EDITOR_MENU_TEXT_END:
        m_document.MoveLines(line_count);
        break;
    case EDITOR_MENU_CLOSE:
        Close();
        break;
    default:
        break;
    }
}

bool TextEditor::Save()
{
    return m_is_new ? SaveAs() : Write(m_path);
}

bool TextEditor::Write(const std::string &path)
{
    if (!WriteTextFile(path, m_document.Text()))
    {
        m_dialogs.TellError(ShownPath(path) + ": " + DescribeFileError(GetLastError()));
        return false;
    }
    m_document.SetSaved();
    m_path = path;
    m_is_new = false;
    return true;
}

// In the same folder. The file that is open is the new one after.
bool TextEditor::SaveAs()
{
    const std::string folder = ParentPath(m_path);
    const KeyboardRequest request = {"Save as", FileNameOf(m_path), IsUsbPath(folder) ? FAT_NAME_MAX : FATX_NAME_MAX, false};
    std::string name;
    if (!m_keyboard.Run(request, name))
    {
        return false;
    }
    const std::string path = JoinPath(folder, name);
    const std::string problem = WhyNotStorable(path, 0);
    if (!problem.empty() || FolderExists(path))
    {
        m_dialogs.TellError(problem.empty() ? Say("%1 is a folder.", name) : problem);
        return false;
    }
    const bool is_other = m_is_new || !EqualsIgnoreCase(path, m_path);
    const bool replaces = is_other && FileExists(path);
    return (!replaces || m_dialogs.Ask("Replace", Say("%1 already exists. Replace it?", name), "Replace")) && Write(path);
}

void TextEditor::Close()
{
    static const LPCWSTR labels[] = {L"Save and close", L"Close without saving", L"Go on editing"};
    static const bool enabled[] = {true, true, true};
    const MenuRequest menu = {L"The text was changed", labels, enabled, (int)ArrayLength(labels), 0, MENU_FOOTER_TOP_LEVEL, NULL};
    if (!m_document.IsChanged())
    {
        m_open = false;
        return;
    }
    m_input.SetTyping(TYPING_OFF);
    const int choice = m_menus.Run(menu);
    m_open = (choice == 0) ? !Save() : choice != 1;
}

TextEditor::View TextEditor::CurrentView() const
{
    const int keys_height = m_keys.Height() + m_layout->panel_gap;
    View view;
    view.box.left = m_layout->margin_left;
    view.box.top = m_layout->panel_top;
    view.box.right = m_layout->margin_right;
    view.box.bottom = m_layout->panel_bottom - (m_shows_keys ? keys_height : 0);
    view.text_top = view.box.top + m_layout->menu_first_item_offset;
    view.text_width = view.box.right - view.box.left - 2 * m_layout->menu_text_inset;
    view.visible_lines = (view.box.bottom - m_layout->menu_selection_inset - view.text_top) / m_layout->file_row_height;
    return view;
}

void TextEditor::KeepCursorVisible()
{
    const View view = CurrentView();
    const size_t line = m_document.CursorLine();
    if (line < m_first_line)
    {
        m_first_line = line;
    }
    if (line >= m_first_line + view.visible_lines)
    {
        m_first_line = line - view.visible_lines + 1;
    }

    m_line_view.Follow(m_document.Line(line), m_document.CursorColumn(), view.text_width);
}

// Also behind its menus
void TextEditor::Draw()
{
    KeepCursorVisible();
    const View view = CurrentView();
    const LPCWSTR hint = m_read_only    ? L"LT/RT: page  Start: menu  B: close"
                         : m_shows_keys ? L"A: type  X: delete  Y: new line  LT/RT: move  B: hide"
                                        : L"A: keys  X: delete  Y: new line  LT/RT: page  Start: menu";
    const std::string title = ShownPath(m_path) + (m_document.IsChanged() ? " *" : "");
    DrawScreenFrame(m_ui, *m_layout, m_read_only ? Translated("Text viewer") : Translated("Text editor"), hint);
    DrawScreenPanel(m_ui, *m_layout, view.box, Widen(title), COLOR_YELLOW);
    for (int i = 0; i < view.visible_lines && m_first_line + i < m_document.LineCount(); i++)
    {
        DrawLine(m_first_line + i, view.text_top + i * m_layout->file_row_height, view);
    }
    if (m_shows_keys)
    {
        m_keys.Draw((view.box.left + view.box.right) / 2, view.box.bottom + m_layout->panel_gap);
    }
    const std::string status =
        FormatText(Translated("Line %d of %d, column %d"), (int)m_document.CursorLine() + 1, (int)m_document.LineCount(), (int)m_document.CursorColumn() + 1);
    DrawScreenStatus(m_ui, *m_layout, status);
}

void TextEditor::DrawLine(size_t line, int top, const View &view)
{
    const POINT place = {view.box.left + m_layout->menu_text_inset, top};
    const std::string &text = m_document.Line(line);
    m_line_view.DrawLine(text, place, view.text_width);
    if (line == m_document.CursorLine())
    {
        m_line_view.DrawCursor(text, m_document.CursorColumn(), place);
    }
}
