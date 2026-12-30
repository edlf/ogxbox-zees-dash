#ifndef ENTRY_PREVIEW_H_
#define ENTRY_PREVIEW_H_

#include "dash_config.h"
#include "dialog_presenter.h"
#include "video.h"

// The video of the menu's selected entry: its own, or one in its game's folder
class EntryPreview
{
  public:
    explicit EntryPreview(Renderer &ui);
    void SetMode(PreviewMode mode);
    // Whatever the mode is, for the next one that starts
    void SetSilent(bool silent)
    {
        m_silent = silent;
    }

    // Percent, for the next one that starts
    void SetVolume(int percent)
    {
        m_volume = percent;
    }

    // Something else is selected, or another screen opens. Starts again by itself
    // with the next Update()s.
    void Stop();
    // Once a frame with what is selected
    void Update(const MenuEntry &entry);
    // Stops it until something else is selected, or plays it again
    void Toggle();

    bool IsShown() const
    {
        return m_video.HasPicture();
    }
    bool IsFullScreen() const
    {
        return m_full_screen && IsShown();
    }
    void SetFullScreen(bool full_screen)
    {
        m_full_screen = full_screen && IsShown();
    }

    // As large as fits, in the middle across. Returns where it ends.
    int Draw(const PanelRect &box);
    void DrawFullScreen(const Layout &layout);

  private:
    Renderer &m_ui;
    PreviewMode m_mode;
    bool m_silent;
    int m_volume;
    Video m_video;
    DWORD m_selection_tick; // When the selection last changed
    bool m_tried;           // It plays, or there is none
    bool m_full_screen;
};

#endif // ENTRY_PREVIEW_H_
