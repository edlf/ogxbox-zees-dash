#ifndef DIALOG_PRESENTER_H_
#define DIALOG_PRESENTER_H_

#include <xtl.h>
#include "gamepad_input.h"
#include "layout.h"
#include "ui.h"
#include <string>
#include <vector>

class IdleTimer;
class ProgressTask;

// What DialogPresenter::RunDialog() says
struct DialogText
{
    LPCWSTR title;
    Color title_color;
    const LPCWSTR *lines;
    int line_count;
};

// RunDialog()'s buttons; without a cancel label (NULL) just OK
struct DialogButtons
{
    LPCWSTR ok_label;
    LPCWSTR cancel_label;
    DWORD time_limit; // Milliseconds until it cancels itself, 0 for none
};

const DialogButtons DIALOG_OK_ONLY = {L"OK", NULL, 0};

// A panel's box on screen, in screen pixels
struct PanelRect
{
    int left;
    int top;
    int right;
    int bottom;
};

enum PanelAnimation
{
    PANEL_OPENING,
    PANEL_CLOSING
};

// What is on screen behind a panel, drawn again every frame so it keeps moving
class ScreenBackdrop
{
  public:
    virtual ~ScreenBackdrop()
    {
    }
    // Inside BeginFrame()/EndFrame()
    virtual void DrawBackdrop() = 0;
};

// Dialogs, messages, and the panels they are drawn in: open, draw, read the pad, close. In screen pixels.
class DialogPresenter
{
  public:
    DialogPresenter(Renderer &ui, GamepadInput &input, ScreenBackdrop &backdrop);
    // Once the video mode and the settings are known
    void Configure(const Layout *layout, bool animations);

    // With a cancel label: OK and Cancel (Cancel selected), true for OK.
    // Without: just OK, any button closes it and it returns true.
    bool RunDialog(const DialogText &text, const DialogButtons &buttons);

    // One wrapped message. Ask() starts on Cancel and is true for OK.
    void Tell(const std::string &title, const std::string &message);
    void TellError(const std::string &message);
    bool Ask(const std::string &title, const std::string &message, const std::string &ok_label);
    // Yes or No; No after time_limit milliseconds without an answer
    bool AskForAWhile(const std::string &title, const std::string &message, DWORD time_limit);
    // message has a %d for the seconds left. False if the console is used before they are over.
    bool CountDown(const std::string &title, const char *message, const IdleTimer &timer);
    // Runs the task on a worker thread with its status, a bar, and B to cancel if it can be
    void RunProgress(ProgressTask &task, const std::string &title);

    // A task is running: a bad moment to leave the dashboard
    bool IsBusy() const
    {
        return m_busy;
    }

    bool IsCopying() const
    {
        return m_copying;
    }

    // For other screens' panels: a frame with what is behind them, then the
    // panel's background, border, title and a line under it
    void BeginPanelFrame();
    void DrawPanel(const PanelRect &box, LPCWSTR title, int first_item_y);
    void DrawPanelFooter(const PanelRect &box, LPCWSTR text, Color color = COLOR_GREY);
    // Opening grows the empty panel from a line across its middle, closing
    // shrinks it back. Off with animations=0.
    void AnimatePanelOpen(const PanelRect &box);
    void AnimatePanelClose(const PanelRect &box);

    // A menu item's selection bar, and the pitch between items
    int MenuItemBarHeight() const;
    int MenuItemHeight() const;

  private:
    enum DialogAnswer
    {
        DIALOG_OPEN,
        DIALOG_OK,
        DIALOG_CANCEL
    };

    // Where a dialog is, and which button is selected
    struct DialogView
    {
        PanelRect box;
        int buttons_y;
        int button_height;
        int ok_x;
        int cancel_x;
        bool ok_selected;
    };

    static const int MESSAGE_LINES_MAX = 10;

    // A message cut into lines that fit, with the pointers DialogText wants
    struct MessageLines
    {
        std::vector<std::wstring> wrapped;
        LPCWSTR shown[MESSAGE_LINES_MAX];
        int count;
    };

    void WrapMessage(const std::string &message, MessageLines &lines) const;
    DialogView PlaceDialog(const DialogText &text, const DialogButtons &buttons) const;
    void DrawDialog(const DialogText &text, const DialogButtons &buttons, const DialogView &view);
    // In a smaller font if it's too wide, then cut
    void DrawTitle(const std::wstring &title, Font font, const PanelRect &area, Color color);
    void DrawDialogButtons(const DialogButtons &buttons, const DialogView &view);
    DialogAnswer HandleDialogButtons(const DialogButtons &buttons, DialogView &view);

    bool RunWrapped(const DialogText &heading, const std::string &message, const DialogButtons &buttons);
    void DrawProgress(const ProgressTask &task, const std::wstring &title, const PanelRect &box);
    void AnimatePanel(const PanelRect &box, PanelAnimation animation);
    const Theme &Colors() const
    {
        return m_ui.GetTheme();
    }

    Renderer &m_ui;
    GamepadInput &m_input;
    ScreenBackdrop &m_backdrop;
    const Layout *m_layout;
    bool m_animations;
    bool m_busy;
    bool m_copying;
};

// What a screen of its own draws and reads with: they must outlive it
struct ScreenTools
{
    Renderer &ui;
    GamepadInput &input;
    DialogPresenter &dialogs;
};

#endif // DIALOG_PRESENTER_H_
