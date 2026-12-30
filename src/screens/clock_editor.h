#ifndef CLOCK_EDITOR_H_
#define CLOCK_EDITOR_H_

#include "clock_fields.h"
#include "dialog_presenter.h"

// Sets the date and time by hand: left and right choose, up and down change
class ClockEditor
{
  public:
    explicit ClockEditor(const ScreenTools &tools);
    void Configure(const Layout *layout);

    // False if it was cancelled
    bool Run(ClockFields &clock);

  private:
    enum Outcome
    {
        EDITOR_OPEN,
        EDITOR_DONE,
        EDITOR_CANCELLED
    };

    PanelRect Box() const;
    void Draw(const ClockFields &clock, int selected);
    Outcome HandleButtons();

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    const Layout *m_layout;
};

#endif // CLOCK_EDITOR_H_
