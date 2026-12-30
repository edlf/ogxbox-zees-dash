#ifndef KEY_GRID_H_
#define KEY_GRID_H_

#include "dialog_presenter.h"
#include "gamepad_input.h"
#include "layout.h"

// The on-screen keys: letters, capitals, symbols and accented letters, and the selected one
class KeyGrid
{
  public:
    // The last key writes '\n'
    KeyGrid(Renderer &ui, DialogPresenter &dialogs, LPCWSTR last_key);
    void Configure(const Layout *layout);

    void Reset();
    void NextPage();
    // Once a frame with what is held. Wraps around.
    void MoveSelection(int digital_buttons);
    // What the selected key writes: '\b' to delete, 0 for the key that shows
    // the next page
    char Press();

    int Height() const;
    void Draw(int center, int top);

  private:
    void DrawKey(LPCWSTR label, const PanelRect &key, bool selected);
    PanelRect PlaceKey(int row, int column, int columns_wide) const;

    Renderer &m_ui;
    DialogPresenter &m_dialogs;
    LPCWSTR m_last_key;
    const Layout *m_layout;
    int m_page;
    int m_row; // The last one has the named keys
    int m_column;
    DpadRepeat m_vertical;
    DpadRepeat m_horizontal;
};

#endif // KEY_GRID_H_
