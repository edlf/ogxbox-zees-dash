#ifndef KEYBOARD_H_
#define KEYBOARD_H_

#include "dialog_presenter.h"
#include "gamepad_input.h"
#include "key_grid.h"
#include "layout.h"
#include "line_view.h"
#include "text_document.h"
#include <string>

struct KeyboardRequest
{
    std::string title;
    std::string text; // To start with
    size_t max_length;
    bool masked; // A password
};

// Asks for a line of text with the on-screen keys. A USB keyboard types into it
// directly.
class Keyboard
{
  public:
    explicit Keyboard(const ScreenTools &tools);
    void Configure(const Layout *layout);

    // False if it was cancelled
    bool Run(const KeyboardRequest &request, std::string &text);

  private:
    enum Outcome
    {
        KEYBOARD_OPEN,
        KEYBOARD_DONE,
        KEYBOARD_CANCELLED
    };

    PanelRect Box() const;
    void Draw(const KeyboardRequest &request);
    void DrawTextField(const KeyboardRequest &request, const PanelRect &field);
    void MoveCursor();
    Outcome HandleButtons(size_t max_length);
    // Also what isn't written: '\n' is OK, and see TypingMode
    Outcome Type(char character, size_t max_length);

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    const Layout *m_layout;
    KeyGrid m_keys;
    TextDocument m_text; // Only its first line
    LineView m_line_view;
    DpadRepeat m_cursor_move;
};

#endif // KEYBOARD_H_
