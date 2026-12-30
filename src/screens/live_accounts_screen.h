#ifndef LIVE_ACCOUNTS_SCREEN_H_
#define LIVE_ACCOUNTS_SCREEN_H_

#include "account_store.h"
#include "dialog_presenter.h"
#include "drives.h"
#include "list_view.h"
#include "menu_runner.h"
#include "screen.h"
#include "unit_locations.h"
#include <string>
#include <vector>

struct LiveAccountsParts
{
    ScreenTools tools;
    MenuRunner &menus;
    const Drives &drives;
};

// The Xbox Live accounts on the hard disk or a memory unit: copies and deletes
// them
class LiveAccountsScreen : public Screen
{
  public:
    explicit LiveAccountsScreen(const LiveAccountsParts &parts);
    void Configure(const Layout *layout);

    void Run();
    void Draw();

  private:
    void Reload();
    void HandleButtons();
    void ShowMenu();
    void Copy();
    void Delete();
    // False if the user doesn't want to lose what is there
    bool ConfirmReplacing(const SaveLocation &target, const LiveAccount &account);
    void DrawList();
    void DrawDetails();

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    const Layout *m_layout;

    AccountStore m_store;
    UnitLocations m_locations;
    std::vector<LiveAccount> m_accounts;
    ListView m_list;
    bool m_readable;
    bool m_open;
};

#endif // LIVE_ACCOUNTS_SCREEN_H_
