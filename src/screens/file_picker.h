#ifndef FILE_PICKER_H_
#define FILE_PICKER_H_

#include "current_screen.h"
#include "file_pane.h"
#include "screen.h"
#include <string>

struct FilePickerParts
{
    ScreenTools tools;
    CurrentScreen &screen;
    const Drives &drives;
};

struct FileQuestion
{
    std::string title;
    const char *extensions; // " png jpg ", with a space around each. NULL for a folder.
    std::string start;      // A file or folder, or empty
};

// Asks for a file or a folder
class FilePicker : public Screen
{
  public:
    explicit FilePicker(const FilePickerParts &parts);
    void Configure(const Layout *layout);

    // False if it was cancelled
    bool Run(const FileQuestion &question, std::string &path);
    void Draw();

  private:
    // The start, or where the last one was found
    void OpenStart(const std::string &start);
    void HandleButtons();
    void OpenSelected();
    void GoUp();
    void Choose(const std::string &path);
    void TellProblem(const std::string &problem);
    ListArea RowsArea() const;

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    CurrentScreen &m_screen;
    const Layout *m_layout;
    FilePane m_pane;
    std::string m_title;
    std::string m_last_folder;
    std::string m_chosen;
    bool m_wants_folder;
    bool m_open;
};

#endif // FILE_PICKER_H_
