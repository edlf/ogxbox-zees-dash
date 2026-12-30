#ifndef CURRENT_SCREEN_H_
#define CURRENT_SCREEN_H_

#include "dialog_presenter.h"
#include "screen.h"

// The full screen the panels are drawn over
class CurrentScreen : public ScreenBackdrop
{
  public:
    explicit CurrentScreen(Renderer &ui) : m_ui(ui), m_screen(NULL)
    {
    }
    void Show(Screen *screen)
    {
        m_screen = screen;
    }
    // NULL: only the background
    Screen *Shown() const
    {
        return m_screen;
    }
    void DrawBackdrop()
    {
        if (m_screen != NULL)
        {
            m_screen->Draw();
        }
        else
        {
            m_ui.DrawBackground();
        }
    }

  private:
    Renderer &m_ui;
    Screen *m_screen;
};

#endif // CURRENT_SCREEN_H_
