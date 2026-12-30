#ifndef SERVERS_SCREEN_H_
#define SERVERS_SCREEN_H_

#include "config_store.h"
#include "ftp_browser.h"
#include "server_editor.h"

struct ServersParts
{
    FileManagerParts files;
    FilePicker &file_picker;
    ConfigStore &config;
};

// The FTP servers in Config.json and the Xboxes that were found, to connect to
class ServersScreen : public Screen
{
  public:
    explicit ServersScreen(const ServersParts &parts);
    void Configure(const Layout *layout);

    void Run();
    void Draw();

  private:
    size_t SavedCount() const
    {
        return m_config.Config().Servers().size();
    }
    // The selected one was found
    bool IsFound() const
    {
        return (size_t)m_list.Selected() >= SavedCount();
    }
    // Only if there is one
    const RemoteServer &Selected() const
    {
        return m_servers[m_list.Selected()];
    }
    void Find();
    void FindAgain();
    // The saved ones, then the found ones that aren't saved
    void ShowServers(int selected);
    void Save(const std::vector<RemoteServer> &servers);

    void HandleButtons();
    void ShowMenu();
    void Connect(const RemoteServer &server);
    void QuickConnect();
    void AddServer(const RemoteServer &start);
    void EditSelected();
    void DeleteSelected();
    void ShowLog();
    void DrawList();
    void DrawDetails();

    Renderer &m_ui;
    GamepadInput &m_input;
    DialogPresenter &m_dialogs;
    MenuRunner &m_menus;
    CurrentScreen &m_screen;
    ConfigStore &m_config;
    ServerEditor m_editor;
    FtpLog m_messages;
    FtpLogScreen m_log;
    FtpClient m_client;
    FtpBrowser m_browser;
    const Layout *m_layout;
    std::vector<RemoteServer> m_found;
    std::vector<RemoteServer> m_servers; // The list's
    RemoteServer m_quick;                // Kept for the next time
    ListView m_list;
    bool m_open;
};

#endif // SERVERS_SCREEN_H_
