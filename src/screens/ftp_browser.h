#ifndef FTP_BROWSER_H_
#define FTP_BROWSER_H_

#include "file_actions.h"
#include "file_pane.h"
#include "ftp_log_screen.h"
#include "ftp_transfer.h"
#include "remote_pane.h"
#include "transfer_queue.h"

enum BrowserMenuItem : int;

// The drives in one pane, a connected FTP server in the other
class FtpBrowser : public Screen
{
  public:
    FtpBrowser(const FileManagerParts &parts, FtpClient &client, FtpLogScreen &log);
    void Configure(const Layout *layout)
    {
        m_layout = layout;
    }
    // Once the client is connected, with the first folder. Until it's left.
    void Run(const RemoteFolder &folder);
    void Draw();

  private:
    enum PaneIndex
    {
        PANE_LOCAL,
        PANE_REMOTE
    };

    EntryPane &Active();
    bool IsRemote() const
    {
        return m_active == PANE_REMOTE;
    }
    // Shows its problem if it fails
    bool RunTask(FtpTask &task, const std::string &title);
    void OpenRemote(const std::string &path, const std::string &selected);
    void Reload();
    void TellProblem(const std::string &problem);

    void HandleButtons();
    void HandleAnalogButton(int button);
    void OpenSelected();
    void GoUp();
    void AskToLeave();

    void ShowMenu();
    void HandleMenuChoice(BrowserMenuItem choice);
    // False if it was cancelled, or can't be
    bool AddToQueue();
    bool ConfirmReplacing(const std::vector<std::string> &names) const;
    void Transfer();
    void ShowQueue();
    void ShowLog();

    void Delete();
    void DeleteRemote();
    void Rename();
    void CreateFolder();
    void AskCommand();
    void ControlXbox();
    // Then tells what the server said, or reads the folder again
    void SendCommand(const std::string &command);
    void ChangeRemote(const std::vector<std::string> &commands);

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    Keyboard &m_keyboard;
    CurrentScreen &m_screen;
    FileActions m_files;
    FtpClient &m_client;
    FtpLogScreen &m_log;
    const Layout *m_layout;
    FilePane m_local;
    RemotePane m_remote;
    TransferQueue m_queue;
    PaneIndex m_active;
    bool m_open;
};

#endif // FTP_BROWSER_H_
