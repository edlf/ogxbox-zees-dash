#ifndef ENTRY_EDITOR_H_
#define ENTRY_EDITOR_H_

#include "file_picker.h"
#include "keyboard.h"
#include "menu_entries.h"
#include "menu_runner.h"
#include <string>

struct EntryEditorParts
{
    ScreenTools tools;
    MenuRunner &menus;
    Keyboard &keyboard;
    FilePicker &files;
};

// Asks what an entry of the menu is called and what it does
class EntryEditor
{
  public:
    explicit EntryEditor(const EntryEditorParts &parts);

    // Changes entry until its menu closes
    void Run(MenuEntry &entry);
    // What a new item does, and its name. False if it was cancelled.
    bool AskItem(MenuEntry &item);
    bool AskName(std::string &name);

  private:
    void Change(int field, MenuEntry &entry);
    void ChangeItem(int field, MenuEntry &item);
    void ChangeList(int field, MenuEntry &list);
    // False if nothing was chosen
    bool AskAction(MenuEntry &item);
    bool ChooseAction(std::string &action);
    void ChangePicture(MenuEntry &entry);
    void ChangePreview(MenuEntry &entry);
    // False if the menu was left. An empty path means the automatic one.
    bool AskFile(const FileQuestion &question, std::string &path);
    void ChangeFolders(MenuEntry &list);
    bool AskText(const std::string &title, std::string &text);

    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    Keyboard &m_keyboard;
    FilePicker &m_files;
};

#endif // ENTRY_EDITOR_H_
