#include "ftp_log_screen.h"
#include "files.h"
#include "pane_view.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "setting_labels.h"
#include "text_fit.h"
#include "text_utils.h"
#include "translation.h"

static const char LOG_FOLDER[] = "E:\\";
static const int LOG_NUMBER_MAX = 9999;

FtpLogScreen::FtpLogScreen(const ScreenTools &tools, MenuRunner &menus, FtpLog &log)
    : m_ui(tools.ui), m_input(tools.input), m_dialogs(tools.dialogs), m_menus(menus), m_log(log), m_layout(&g_Layout480), m_open(false)
{
}

ListArea FtpLogScreen::Rows() const
{
    const PaneView view(m_ui, *m_layout);
    return view.Rows(view.WholeBox());
}

void FtpLogScreen::Run()
{
    m_open = true;
    m_list.Reset((int)m_log.Lines().size(), (int)m_log.Lines().size() - 1);
    m_input.WaitForRelease();
    while (m_open)
    {
        m_list.Prepare(Rows());
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
    }
    m_input.WaitForRelease();
}

void FtpLogScreen::HandleButtons()
{
    const int buttons = m_input.DigitalButtons();
    m_list.HandleDirections(buttons, Rows());
    if (buttons & XINPUT_GAMEPAD_START)
    {
        ShowMenu();
    }
    else if ((buttons & XINPUT_GAMEPAD_BACK) || m_input.AnalogButton() == XINPUT_GAMEPAD_B)
    {
        m_open = false;
    }
}

void FtpLogScreen::ShowMenu()
{
    enum
    {
        LOG_SAVE,
        LOG_CLEAR
    };
    SettingLabels labels;
    labels.Add("Save it", !m_log.Lines().empty());
    labels.Add("Clear it", !m_log.Lines().empty());
    m_input.WaitForRelease();
    switch (labels.Run(m_menus, L"FTP log", LOG_SAVE, MENU_FOOTER_TOP_LEVEL))
    {
    case LOG_SAVE:
        Save();
        break;
    case LOG_CLEAR:
        m_log.Clear();
        m_list.Reset(0, 0);
        break;
    default:
        break;
    }
}

void FtpLogScreen::Save()
{
    std::string path;
    int number = 1;
    do
    {
        path = JoinPath(LOG_FOLDER, FormatText("FtpLog%04d.txt", number));
        number++;
    } while (FileExists(path) && number <= LOG_NUMBER_MAX);
    if (WriteTextFile(path, m_log.Text()))
    {
        m_dialogs.Tell("FTP log", Say("It is in %1.", path));
    }
    else
    {
        m_dialogs.TellError(path + ": " + DescribeFileError(GetLastError()));
    }
}

static Color color_of(FtpLogKind kind)
{
    switch (kind)
    {
    case FTP_LOG_COMMAND:
        return COLOR_WHITE;
    case FTP_LOG_REPLY:
        return COLOR_GREEN;
    case FTP_LOG_PROBLEM:
        return COLOR_RED;
    default:
        return COLOR_GREY;
    }
}

void FtpLogScreen::Draw()
{
    const PaneView view(m_ui, *m_layout);
    const ListArea area = Rows();
    const int left = area.left + m_layout->menu_selection_inset;
    const int width = area.right - m_layout->menu_selection_inset - left;
    DrawScreenFrame(m_ui, *m_layout, "FTP log", L"Up/Down: scroll   Left/Right: page   B: back   Start: menu");
    DrawScreenPanel(m_ui, *m_layout, view.WholeBox(), L"Commands and answers", COLOR_WHITE);
    if (m_list.Count() > 0)
    {
        m_list.DrawBar(m_ui, area, m_ui.GetTheme().selection);
    }
    for (int i = m_list.FirstVisible(); i < m_list.EndVisible(area); i++)
    {
        const FtpLogLine &line = m_log.Lines()[i];
        const int top = ListView::RowTop(area, i - m_list.FirstVisible());
        m_ui.Text(FONT_TEXT,
                  FitText(m_ui, FONT_TEXT, Widen(line.text), width).c_str(),
                  left,
                  m_ui.TextYCentered(FONT_TEXT, top, top + area.bar_height),
                  color_of(line.kind));
    }
    m_list.DrawScrollBar(m_ui, area);
    DrawScreenStatus(m_ui, *m_layout, FormatText(Translated("%d lines"), m_list.Count()));
}
