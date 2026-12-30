#include "dialog_presenter.h"
#include "array_length.h"
#include "idle_timer.h"
#include "progress_task.h"
#include "text_fit.h"
#include "text_utils.h"
#include "translation.h"
#include <stdio.h>
#include <string.h>

DialogPresenter::DialogPresenter(Renderer &ui, GamepadInput &input, ScreenBackdrop &backdrop)
    : m_ui(ui), m_input(input), m_backdrop(backdrop), m_layout(&g_Layout480), m_animations(true), m_busy(false), m_copying(false)
{
}

void DialogPresenter::Configure(const Layout *layout, bool animations)
{
    m_layout = layout;
    m_animations = animations;
}

int DialogPresenter::MenuItemBarHeight() const
{
    return m_ui.TextBoxHeight(FONT_TEXT, m_layout->menu_item_padding);
}

int DialogPresenter::MenuItemHeight() const
{
    return MenuItemBarHeight() + m_layout->menu_item_gap;
}

// With a cancel label: OK and Cancel (Cancel selected), true for OK.
// Without: just OK, any button closes it and it returns true.
bool DialogPresenter::RunDialog(const DialogText &text, const DialogButtons &buttons)
{
    DialogView view = PlaceDialog(text, buttons);
    m_input.WaitForRelease();
    AnimatePanelOpen(view.box);

    const DWORD opened = GetTickCount();
    DialogAnswer answer = DIALOG_OPEN;
    while (answer == DIALOG_OPEN)
    {
        DrawDialog(text, buttons, view);
        if (m_input.Read() && m_input.AnyPressed())
        {
            m_input.WaitForRelease();
            answer = HandleDialogButtons(buttons, view);
        }
        if (answer == DIALOG_OPEN && buttons.time_limit != 0 && GetTickCount() - opened >= buttons.time_limit)
        {
            answer = DIALOG_CANCEL;
        }
    }

    // Every way out closes the box
    AnimatePanelClose(view.box);
    return answer == DIALOG_OK;
}

// Centred, as tall as its lines; Cancel is selected to start with
DialogPresenter::DialogView DialogPresenter::PlaceDialog(const DialogText &text, const DialogButtons &buttons) const
{
    const bool has_cancel = (buttons.cancel_label != NULL);
    const int lines_height = m_layout->dialog_title_height + text.line_count * m_layout->dialog_line_height + m_layout->dialog_padding;

    DialogView view;
    view.button_height = m_ui.TextBoxHeight(FONT_TEXT, m_layout->dialog_button_padding);
    const int height = lines_height + view.button_height + m_layout->dialog_padding;
    const int top = (m_layout->height - height) / 2;
    const PanelRect box = {m_layout->dialog_left, top, m_layout->dialog_right, top + height};
    view.box = box;
    view.buttons_y = top + lines_height;

    const int buttons_width = has_cancel ? 2 * m_layout->dialog_button_width + m_layout->dialog_button_gap : m_layout->dialog_button_width;
    view.ok_x = (m_layout->width - buttons_width) / 2;
    view.cancel_x = view.ok_x + m_layout->dialog_button_width + m_layout->dialog_button_gap;
    view.ok_selected = !has_cancel;
    return view;
}

void DialogPresenter::DrawDialog(const DialogText &text, const DialogButtons &buttons, const DialogView &view)
{
    const PanelRect &box = view.box;
    m_ui.BeginFrame();
    m_backdrop.DrawBackdrop();

    m_ui.Rect((FLOAT)box.left, (FLOAT)box.top, (FLOAT)box.right, (FLOAT)box.bottom, Colors().panel, Colors().panel);
    m_ui.Outline((FLOAT)box.left, (FLOAT)box.top, (FLOAT)box.right, (FLOAT)box.bottom, Colors().panel_border);
    const int title_top = box.top + m_layout->dialog_title_offset;
    const int title_bottom = title_top + m_ui.FontHeight(FONT_TITLE);
    const PanelRect title_area = {box.left, title_top, box.right, title_bottom};
    DrawTitle(Translated(text.title), FONT_TITLE, title_area, text.title_color);

    const int header_line_y = (title_bottom + box.top + m_layout->dialog_title_height) / 2;
    m_ui.Rect((FLOAT)(box.left + m_layout->menu_selection_inset),
              (FLOAT)header_line_y,
              (FLOAT)(box.right - m_layout->menu_selection_inset),
              (FLOAT)(header_line_y + 1),
              Colors().panel_line,
              Colors().panel_line);

    for (int i = 0; i < text.line_count; i++)
    {
        const int y = box.top + m_layout->dialog_title_height + i * m_layout->dialog_line_height;
        m_ui.Text(FONT_TEXT, text.lines[i], box.left + m_layout->dialog_text_inset, y, COLOR_LIGHT_GREY);
    }

    DrawDialogButtons(buttons, view);
    m_ui.EndFrame();
}

void DialogPresenter::DrawTitle(const std::wstring &title, Font font, const PanelRect &area, Color color)
{
    const int width = area.right - area.left - 2 * m_layout->menu_selection_inset;
    const Font smaller = (font == FONT_TITLE) ? FONT_TEXT : FONT_SMALL;
    const Font fitting = (m_ui.TextWidth(font, title.c_str()) > width) ? smaller : font;
    const std::wstring fitted = FitText(m_ui, fitting, title, width);
    m_ui.Text(fitting, fitted.c_str(), (area.left + area.right) / 2, m_ui.TextYCentered(fitting, area.top, area.bottom), color, XFONT_CENTER);
}

void DialogPresenter::DrawDialogButtons(const DialogButtons &buttons, const DialogView &view)
{
    const int count = (buttons.cancel_label != NULL) ? 2 : 1;
    for (int button = 0; button < count; button++)
    {
        const bool is_ok = (button == 0);
        const int x = is_ok ? view.ok_x : view.cancel_x;
        const int y = view.buttons_y;
        const bool selected = (is_ok == view.ok_selected);
        const D3DCOLOR color = selected ? Colors().selection : Colors().button;

        m_ui.Rect((FLOAT)x, (FLOAT)y, (FLOAT)(x + m_layout->dialog_button_width), (FLOAT)(y + view.button_height), color, color);
        m_ui.Text(FONT_TEXT,
                  Translated(is_ok ? buttons.ok_label : buttons.cancel_label).c_str(),
                  x + m_layout->dialog_button_width / 2,
                  m_ui.TextYCentered(FONT_TEXT, y, y + view.button_height),
                  selected ? COLOR_YELLOW : COLOR_WHITE,
                  XFONT_CENTER);
    }
}

// Only OK: A, B, Back or Start close it. With Cancel: Left/Right pick, A
// answers, B, Back or Start cancel.
DialogPresenter::DialogAnswer DialogPresenter::HandleDialogButtons(const DialogButtons &buttons, DialogView &view)
{
    const int analog = m_input.AnalogButton();
    const int digital = m_input.DigitalButtons();
    const bool cancel = (analog == XINPUT_GAMEPAD_B) || (digital & (XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_START)) != 0;

    if (buttons.cancel_label == NULL)
    {
        return (cancel || analog == XINPUT_GAMEPAD_A) ? DIALOG_OK : DIALOG_OPEN;
    }
    if (cancel)
    {
        return DIALOG_CANCEL;
    }
    if (digital & (XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT))
    {
        view.ok_selected = !view.ok_selected;
        return DIALOG_OPEN;
    }
    if (analog == XINPUT_GAMEPAD_A)
    {
        return view.ok_selected ? DIALOG_OK : DIALOG_CANCEL;
    }
    return DIALOG_OPEN;
}

// The shared panel: background, border, title and a line under it
void DialogPresenter::BeginPanelFrame()
{
    m_ui.BeginFrame();
    m_backdrop.DrawBackdrop();
}

void DialogPresenter::DrawPanel(const PanelRect &box, LPCWSTR title, int first_item_y)
{
    const int left = box.left;
    const int top = box.top;
    const int right = box.right;
    const int bottom = box.bottom;
    m_ui.Rect((FLOAT)left, (FLOAT)top, (FLOAT)right, (FLOAT)bottom, Colors().panel, Colors().panel);
    m_ui.Outline((FLOAT)left, (FLOAT)top, (FLOAT)right, (FLOAT)bottom, Colors().panel_border);

    const int title_top = top + m_layout->menu_title_offset;
    const int title_bottom = title_top + m_ui.FontHeight(FONT_TEXT);
    const PanelRect title_area = {left, title_top, right, title_bottom};
    DrawTitle(Translated(title), FONT_TEXT, title_area, COLOR_WHITE);

    const int header_line_y = (title_bottom + first_item_y) / 2;
    m_ui.Rect((FLOAT)(left + m_layout->menu_selection_inset),
              (FLOAT)header_line_y,
              (FLOAT)(right - m_layout->menu_selection_inset),
              (FLOAT)(header_line_y + 1),
              Colors().panel_line,
              Colors().panel_line);
}

void DialogPresenter::DrawPanelFooter(const PanelRect &box, LPCWSTR text, Color color)
{
    const std::wstring translated = Translated(text);
    const int room = box.right - box.left - 2 * m_layout->menu_selection_inset;
    const Font font = (m_ui.TextWidth(FONT_TEXT, translated.c_str()) > room) ? FONT_SMALL : FONT_TEXT;
    const int text_y = box.bottom - m_layout->menu_footer_height + m_layout->menu_footer_text_offset;
    m_ui.Text(font, translated.c_str(), (box.left + box.right) / 2, text_y, color, XFONT_CENTER);
}

// Open or close time
static const DWORD PANEL_ANIMATION_MS = 150;

// Timed, so it takes as long in 480 and 720
void DialogPresenter::AnimatePanelOpen(const PanelRect &box)
{
    AnimatePanel(box, PANEL_OPENING);
}

void DialogPresenter::AnimatePanelClose(const PanelRect &box)
{
    AnimatePanel(box, PANEL_CLOSING);
}

void DialogPresenter::AnimatePanel(const PanelRect &box, PanelAnimation animation)
{
    if (!m_animations)
    {
        return;
    }

    const FLOAT center = (box.top + box.bottom) / 2.0f;
    const FLOAT full_half = (box.bottom - box.top) / 2.0f;
    const DWORD start = GetTickCount();

    while (true)
    {
        const DWORD elapsed = GetTickCount() - start;
        if (elapsed >= PANEL_ANIMATION_MS)
        {
            return;
        }

        // How far open, 0 to 1; closing runs backwards
        FLOAT t = (FLOAT)elapsed / (FLOAT)PANEL_ANIMATION_MS;
        if (animation == PANEL_CLOSING)
        {
            t = 1.0f - t;
        }
        const FLOAT eased = 1.0f - (1.0f - t) * (1.0f - t);
        FLOAT half = full_half * eased;
        if (half < 0.5f)
        {
            half = 0.5f; // A one pixel line at the start (and the end of closing)
        }

        m_ui.BeginFrame();
        m_backdrop.DrawBackdrop();
        m_ui.Rect((FLOAT)box.left, center - half, (FLOAT)box.right, center + half, Colors().panel, Colors().panel);
        m_ui.Outline((FLOAT)box.left, center - half, (FLOAT)box.right, center + half, Colors().panel_border);
        m_ui.EndFrame();
    }
}

void DialogPresenter::WrapMessage(const std::string &message, MessageLines &lines) const
{
    const int width = m_layout->dialog_right - m_layout->dialog_left - 2 * m_layout->dialog_text_inset;
    lines.wrapped = WrapText(m_ui, FONT_TEXT, Widen(message), width);
    lines.count = min((int)lines.wrapped.size(), MESSAGE_LINES_MAX);
    for (int i = 0; i < lines.count; i++)
    {
        lines.shown[i] = lines.wrapped[i].c_str();
    }
}

// The heading's title and color over message, cut into lines that fit
bool DialogPresenter::RunWrapped(const DialogText &heading, const std::string &message, const DialogButtons &buttons)
{
    MessageLines lines;
    WrapMessage(Translated(message), lines);
    const DialogText text = {heading.title, heading.title_color, lines.shown, lines.count};
    return RunDialog(text, buttons);
}

void DialogPresenter::Tell(const std::string &title, const std::string &message)
{
    const std::wstring wide_title = Widen(title);
    RunWrapped(DialogText{wide_title.c_str(), COLOR_WHITE, NULL, 0}, message, DIALOG_OK_ONLY);
}

void DialogPresenter::TellError(const std::string &message)
{
    RunWrapped(DialogText{L"Error", COLOR_WARNING, NULL, 0}, message, DIALOG_OK_ONLY);
}

bool DialogPresenter::Ask(const std::string &title, const std::string &message, const std::string &ok_label)
{
    const std::wstring wide_title = Widen(title);
    const std::wstring wide_ok = Widen(ok_label);
    return RunWrapped(DialogText{wide_title.c_str(), COLOR_WHITE, NULL, 0}, message, DialogButtons{wide_ok.c_str(), L"Cancel", 0});
}

bool DialogPresenter::AskForAWhile(const std::string &title, const std::string &message, DWORD time_limit)
{
    const std::wstring wide_title = Widen(title);
    return RunWrapped(DialogText{wide_title.c_str(), COLOR_WHITE, NULL, 0}, message, DialogButtons{L"Yes", L"No", time_limit});
}

// Any button closes it: that is a use of the console, so the timer isn't ending any more
bool DialogPresenter::CountDown(const std::string &title, const char *message, const IdleTimer &timer)
{
    static const DialogButtons buttons = {L"Stay on", NULL, 0};
    const std::wstring wide_title = Widen(title);
    MessageLines lines;
    WrapMessage(FormatText(Translated(message), timer.SecondsLeft(GetTickCount())), lines);
    DialogText text = {wide_title.c_str(), COLOR_WARNING, lines.shown, lines.count};
    const DialogView view = PlaceDialog(text, buttons);
    AnimatePanelOpen(view.box);
    int seconds = timer.SecondsLeft(GetTickCount());
    while (timer.IsEnding(GetTickCount()) && seconds > 0)
    {
        WrapMessage(FormatText(Translated(message), seconds), lines);
        text.line_count = lines.count;
        DrawDialog(text, buttons, view);
        m_input.Read();
        seconds = timer.SecondsLeft(GetTickCount());
    }
    AnimatePanelClose(view.box);
    m_input.WaitForRelease();
    return seconds == 0;
}

static DWORD WINAPI run_progress_task(LPVOID parameter)
{
    static_cast<ProgressTask *>(parameter)->Run();
    return 0;
}

// Tasks walk folders recursively
static const DWORD PROGRESS_THREAD_STACK = 256 * 1024;
// Shorter work doesn't open a window at all
static const DWORD PROGRESS_WINDOW_DELAY_MS = 250;

void DialogPresenter::RunProgress(ProgressTask &task, const std::string &title)
{
    task.SetWatched(true);
    HANDLE thread = CreateThread(NULL, PROGRESS_THREAD_STACK, run_progress_task, &task, 0, NULL);
    if (thread == NULL)
    {
        task.SetWatched(false);
        task.Run();
        return;
    }
    m_busy = true;
    m_copying = task.IsCopying();
    m_input.WaitForRelease();
    if (WaitForSingleObject(thread, PROGRESS_WINDOW_DELAY_MS) == WAIT_TIMEOUT)
    {
        const std::wstring wide_title = Widen(title);
        const int height = m_layout->menu_first_item_offset + (task.IsCopying() ? 3 : 2) * MenuItemHeight() + m_layout->menu_footer_height;
        const int top = (m_layout->height - height) / 2;
        const PanelRect box = {m_layout->dialog_left, top, m_layout->dialog_right, top + height};
        AnimatePanelOpen(box);
        while (WaitForSingleObject(thread, 0) == WAIT_TIMEOUT)
        {
            DrawProgress(task, wide_title, box);
            if (m_input.Read() && m_input.AnalogButton() == XINPUT_GAMEPAD_B)
            {
                task.Cancel();
            }
            if (task.IsAsking())
            {
                task.Answer(Ask("Error", Say("%1 Skip it and go on with the others?", task.Problem()), "Continue"));
            }
        }
        AnimatePanelClose(box);
    }
    CloseHandle(thread);
    m_busy = false;
    m_copying = false;
    m_input.WaitForRelease();
}

void DialogPresenter::DrawProgress(const ProgressTask &task, const std::wstring &title, const PanelRect &box)
{
    const int first_item_y = box.top + m_layout->menu_first_item_offset;
    const int left = box.left + m_layout->dialog_text_inset;
    const int right = box.right - m_layout->dialog_text_inset;
    BeginPanelFrame();
    DrawPanel(box, title.c_str(), first_item_y);

    const std::wstring status = FitText(m_ui, FONT_TEXT, Widen(Translated(task.Status())), right - left);
    m_ui.Text(FONT_TEXT, status.c_str(), left, m_ui.TextYCentered(FONT_TEXT, first_item_y, first_item_y + MenuItemBarHeight()), COLOR_LIGHT_GREY);

    const FLOAT bar_top = (FLOAT)(first_item_y + MenuItemHeight() + m_layout->menu_item_padding);
    const FLOAT bar_bottom = (FLOAT)(first_item_y + MenuItemHeight() + MenuItemBarHeight() - m_layout->menu_item_padding);
    const FLOAT filled = (FLOAT)left + (FLOAT)((right - left) * task.Percent() / 100);
    m_ui.Rect((FLOAT)left, bar_top, (FLOAT)right, bar_bottom, Colors().button, Colors().button);
    m_ui.Rect((FLOAT)left, bar_top, filled, bar_bottom, Colors().map_standard, Colors().map_standard);
    m_ui.Outline((FLOAT)left, bar_top, (FLOAT)right, bar_bottom, Colors().panel_border);

    const int pace_top = first_item_y + 2 * MenuItemHeight();
    m_ui.Text(FONT_TEXT, Widen(task.Pace()).c_str(), left, m_ui.TextYCentered(FONT_TEXT, pace_top, pace_top + MenuItemBarHeight()), COLOR_LIGHT_GREY);

    if (task.CanCancel())
    {
        DrawPanelFooter(box, task.IsCancelled() ? L"Cancelling..." : L"B: cancel");
    }
    m_ui.EndFrame();
}
