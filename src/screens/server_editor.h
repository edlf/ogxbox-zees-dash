#ifndef SERVER_EDITOR_H_
#define SERVER_EDITOR_H_

#include "file_picker.h"
#include "keyboard.h"
#include "menu_runner.h"
#include "remote_servers.h"

struct ServerEditorParts
{
    MenuRunner &menus;
    Keyboard &keyboard;
    FilePicker &files;
};

// Asks for an FTP server's settings
class ServerEditor
{
  public:
    explicit ServerEditor(const ServerEditorParts &parts);

    void Edit(RemoteServer &server);
    // For once, without a name. False if it isn't to connect.
    bool AskConnection(RemoteServer &server);
    // False if it was cancelled
    bool AskText(const std::string &title, std::string &text);

  private:
    void Change(int field, RemoteServer &server);
    void AskHost(std::string &host);
    void AskPassword(std::string &password);
    void AskPort(int &port);
    void AskLocalFolder(std::string &folder);

    MenuRunner &m_menus;
    Keyboard &m_keyboard;
    FilePicker &m_files;
};

#endif // SERVER_EDITOR_H_
