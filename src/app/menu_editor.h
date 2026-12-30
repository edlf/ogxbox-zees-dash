#ifndef MENU_EDITOR_H_
#define MENU_EDITOR_H_

#include "config_store.h"
#include "entry_editor.h"
#include "game_library.h"
#include "home_screen.h"

struct MenuEditorParts
{
    ScreenTools tools;
    MenuRunner &menus;
    EntryEditor &entries;
    HomeScreen &home;
    ConfigStore &config;
    GameLibrary &library;
};

// Changes the menu's open list, on the screen and in Config.json
class MenuEditor
{
  public:
    explicit MenuEditor(const MenuEditorParts &parts);

    // False for lists that aren't in Config.json
    bool CanEdit() const
    {
        return m_home.OpenList().in_config;
    }
    // Asks what to do. entry is the selected one, NULL in an empty list.
    void Run(const MenuEntry *entry);
    // Without asking
    void Drop(const MenuEntry &entry);

  private:
    // A game that was found gets an entry of its own
    void Change(const MenuEntry &entry);
    void Move(const MenuEntry &entry);
    // On the screen only. How far, 0 if it was cancelled.
    int AskSteps();
    void Remove(const MenuEntry &entry);
    void AddItem();
    void AddList();
    void Add(const MenuEntry &entry);
    // The changed config, with the entry at place selected
    void ShowAndSave(const std::vector<int> &place);
    void ShowChanges();

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    EntryEditor &m_entries;
    HomeScreen &m_home;
    ConfigStore &m_config;
    GameLibrary &m_library;
};

#endif // MENU_EDITOR_H_
