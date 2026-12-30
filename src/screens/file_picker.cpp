#include "file_picker.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "text_fit.h"
#include "text_utils.h"
#include "translation.h"

FilePicker::FilePicker(const FilePickerParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_dialogs(parts.tools.dialogs), m_screen(parts.screen), m_layout(&g_Layout480), m_pane(parts.drives),
      m_wants_folder(false), m_open(false)
{
}

void FilePicker::Configure(const Layout *layout)
{
    m_layout = layout;
}

bool FilePicker::Run(const FileQuestion &question, std::string &path)
{
    Screen *const before = m_screen.Shown();
    m_title = question.title;
    m_wants_folder = question.extensions == NULL;
    m_chosen.erase();
    m_pane.ShowOnly(m_wants_folder ? "" : question.extensions);
    OpenStart(question.start);
    m_open = true;
    m_screen.Show(this);
    m_input.WaitForRelease();
    while (m_open)
    {
        m_pane.FollowDrives();
        m_pane.List().Prepare(RowsArea());
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
    }
    m_screen.Show(before);
    m_input.WaitForRelease();
    if (m_chosen.empty())
    {
        return false;
    }
    m_last_folder = m_pane.Folder();
    path = m_chosen;
    return true;
}

void FilePicker::OpenStart(const std::string &start)
{
    const std::string folder = FolderExists(start) ? start : ParentPath(start);
    const bool is_there = IsAbsolutePath(folder) && FolderExists(folder);
    m_pane.OpenFolder(is_there ? folder : m_last_folder);
    m_pane.Select(FileNameOf(start));
}

void FilePicker::HandleButtons()
{
    const int analog = m_input.AnalogButton();
    const bool back = (m_input.DigitalButtons() & XINPUT_GAMEPAD_BACK) != 0;
    if (analog < 0 && !back)
    {
        m_pane.List().HandleDirections(m_input.DigitalButtons(), RowsArea());
        return;
    }
    m_input.WaitForRelease();
    if (back)
    {
        m_open = false;
    }
    else if (analog == XINPUT_GAMEPAD_B)
    {
        GoUp();
    }
    else if (analog == XINPUT_GAMEPAD_A && !m_pane.Entries().empty())
    {
        OpenSelected();
    }
    else if (analog == XINPUT_GAMEPAD_X && m_wants_folder && !m_pane.ShowsDrives())
    {
        Choose(m_pane.Folder());
    }
}

void FilePicker::OpenSelected()
{
    if (m_pane.Selected().is_folder)
    {
        TellProblem(m_pane.OpenSelected());
    }
    else
    {
        Choose(m_pane.SelectedPath());
    }
}

// B in the list of drives leaves
void FilePicker::GoUp()
{
    if (m_pane.ShowsDrives())
    {
        m_open = false;
        return;
    }
    TellProblem(m_pane.GoUp());
}

void FilePicker::Choose(const std::string &path)
{
    m_chosen = path;
    m_open = false;
}

void FilePicker::TellProblem(const std::string &problem)
{
    if (!problem.empty())
    {
        m_dialogs.TellError(problem);
    }
}

ListArea FilePicker::RowsArea() const
{
    ListArea area;
    area.scroll_width = m_layout->menu_selection_inset / 2;
    area.left = m_layout->margin_left + m_layout->menu_selection_inset;
    area.right = m_layout->margin_right - m_layout->menu_selection_inset;
    area.top = m_layout->panel_top + m_layout->menu_first_item_offset;
    area.row_height = m_layout->file_row_height;
    area.bar_height = m_layout->file_row_height;
    area.visible = (m_layout->panel_bottom - m_layout->menu_selection_inset / 2 - area.top) / area.row_height;
    return area;
}

void FilePicker::Draw()
{
    const PanelRect box = {m_layout->margin_left, m_layout->panel_top, m_layout->margin_right, m_layout->panel_bottom};
    const ListArea area = RowsArea();
    const ListView &list = m_pane.List();
    const int left = area.left + m_layout->menu_selection_inset;
    const int width = area.right - m_layout->menu_selection_inset - left;
    DrawScreenFrame(
        m_ui, *m_layout, m_title, m_wants_folder ? L"A: open   X: use this folder   B: up   Back: cancel" : L"A: open or choose   B: up   Back: cancel");
    DrawScreenPanel(m_ui, *m_layout, box, Widen(m_pane.Place()), COLOR_YELLOW);
    if (m_pane.Entries().empty())
    {
        m_ui.Text(
            FONT_TEXT, Translated(m_wants_folder ? L"There are no folders in it." : L"There is nothing to choose here.").c_str(), left, area.top, COLOR_GREY);
        return;
    }
    list.DrawBar(m_ui, area, m_ui.GetTheme().selection);
    for (int i = list.FirstVisible(); i < list.EndVisible(area); i++)
    {
        const int top = ListView::RowTop(area, i - list.FirstVisible());
        const Color color = (i == list.Selected()) ? COLOR_YELLOW : m_pane.Entries()[i].is_folder ? COLOR_WHITE : COLOR_LIGHT_GREY;
        const std::wstring name = FitText(m_ui, FONT_TEXT, Widen(m_pane.RowName(i)), width);
        m_ui.Text(FONT_TEXT, name.c_str(), left, m_ui.TextYCentered(FONT_TEXT, top, top + area.bar_height), color);
    }
    list.DrawScrollBar(m_ui, area);
}
