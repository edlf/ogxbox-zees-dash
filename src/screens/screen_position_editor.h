#ifndef SCREEN_POSITION_EDITOR_H_
#define SCREEN_POSITION_EDITOR_H_

#include "dash_config.h"
#include "dialog_presenter.h"

// Moves and shrinks the picture until all of it is on the TV
class ScreenPositionEditor
{
  public:
    explicit ScreenPositionEditor(const ScreenTools &tools);
    void Configure(const Layout *layout);
    void Run(DashPreferences &preferences);

  private:
    void HandleDpad();
    void Draw();

    Renderer &m_ui;
    GamepadInput &m_input;
    const Layout *m_layout;
    ScreenPlacement m_placement;
    bool m_changes_size; // Or it moves
    DpadRepeat m_horizontal;
    DpadRepeat m_vertical;
};

#endif // SCREEN_POSITION_EDITOR_H_
