#ifndef SAVES_SCREEN_H_
#define SAVES_SCREEN_H_

#include "dialog_presenter.h"
#include "drives.h"
#include "image.h"
#include "keyboard.h"
#include "list_view.h"
#include "menu_runner.h"
#include "save_copy.h"
#include "save_library.h"
#include "screen.h"
#include "unit_locations.h"
#include <string>
#include <vector>

struct SavesParts
{
    ScreenTools tools;
    MenuRunner &menus;
    const Drives &drives;
};

// The games with saves on the hard disk or a memory unit, and each one's saves
class SavesScreen : public Screen
{
  public:
    explicit SavesScreen(const SavesParts &parts);
    void Configure(const Layout *layout);

    // Opens the title's saves if it has any. The hard disk's games otherwise,
    // or with an empty title_id.
    void Run(const std::string &title_id);
    void Draw();

  private:
    const SavedGame *SelectedGame() const;
    // NULL in the list of games
    const SavedItem *SelectedItem() const;
    ListView &OpenList()
    {
        return m_in_game ? m_item_list : m_game_list;
    }

    void SwitchLocation(int step);
    // Reads the location's games. Stays about where it was.
    void Reload();
    void UpdatePicture();
    void ForgetPicture();

    void HandleButtons();
    void OpenSelected();
    void GoBack();
    void ShowMenu();
    void CopyOrMove(bool move);
    // An index into m_locations.All(), or -1
    int AskTarget(const std::vector<unsigned int> &blocks_needed);
    bool ConfirmReplacing(const SaveCopyPlan &plan, const std::string &where);
    void Delete();
    // As they were before the questions. If not, that is told.
    bool AreUnitsTheSame() const;
    bool ConfirmDeleting(std::vector<std::string> &folders);
    unsigned long long FreeBlocks(const SaveLocation &location) const;

    void DrawList();
    void DrawDetails();
    void DrawGameDetails(const SavedGame &game, int top);
    void DrawItemDetails(const SavedItem &item, int top);

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    const Drives &m_drives;
    const Layout *m_layout;

    UnitLocations m_locations;
    unsigned long long m_free_blocks; // Of the shown one
    std::vector<SavedGame> m_games;
    ListView m_game_list;
    ListView m_item_list;
    bool m_in_game;
    bool m_open;

    Image m_picture;
    DWORD m_selection_tick; // When the selection last changed
    bool m_picture_loaded;
};

#endif // SAVES_SCREEN_H_
