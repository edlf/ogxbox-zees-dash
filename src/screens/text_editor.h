#ifndef TEXT_EDITOR_H_
#define TEXT_EDITOR_H_

#include "file_manager_parts.h"
#include "key_grid.h"
#include "line_view.h"
#include "screen.h"
#include "text_document.h"
#include <string>

// Shows and changes a text file, with the on-screen keys or a USB keyboard
class TextEditor : public Screen
{
  public:
    explicit TextEditor(const FileManagerParts &parts);
    void Configure(const Layout *layout);

    static bool IsText(const std::string &path);

    // False if it can't be read, which is told
    bool Open(const std::string &path);
    // Nothing is written, and its name isn't asked, before it's saved
    void OpenNew(const std::string &folder);
    void Run();
    void Draw();

  private:
    // Rows and columns of text that fit
    struct View
    {
        PanelRect box;
        int text_top;
        int text_width;
        int visible_lines;
    };

    View CurrentView() const;
    void HandleKeyboard();
    void HandleButtons();
    void HandleKeyGridButton(int analog);
    void HandleCursorButton(int analog);
    void Type(char character);
    void KeepCursorVisible();
    void ShowMenu();
    void Load(const std::string &path, const std::string &text);
    // These are false if it wasn't saved
    bool Save();
    bool SaveAs();
    bool Write(const std::string &path);
    // Asks about changes that aren't saved
    void Close();
    void DrawLine(size_t line, int top, const View &view);

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    Keyboard &m_keyboard;
    const Layout *m_layout;
    KeyGrid m_keys;
    TextDocument m_document;
    std::string m_path;
    bool m_is_new; // Not on the drive yet
    bool m_read_only;
    bool m_shows_keys;
    size_t m_first_line;
    LineView m_line_view;
    DpadRepeat m_vertical;
    DpadRepeat m_horizontal;
    bool m_open;
};

#endif // TEXT_EDITOR_H_
