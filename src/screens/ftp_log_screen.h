#ifndef FTP_LOG_SCREEN_H_
#define FTP_LOG_SCREEN_H_

#include "dialog_presenter.h"
#include "ftp_log.h"
#include "list_view.h"
#include "menu_runner.h"
#include "screen.h"

// Everything that was said to FTP servers, the last at the bottom
class FtpLogScreen : public Screen
{
  public:
    FtpLogScreen(const ScreenTools &tools, MenuRunner &menus, FtpLog &log);
    void Configure(const Layout *layout)
    {
        m_layout = layout;
    }
    void Run();
    void Draw();

  private:
    void HandleButtons();
    void ShowMenu();
    void Save();
    ListArea Rows() const;

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    FtpLog &m_log;
    const Layout *m_layout;
    ListView m_list;
    bool m_open;
};

#endif // FTP_LOG_SCREEN_H_
