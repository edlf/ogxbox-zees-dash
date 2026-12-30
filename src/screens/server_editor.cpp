#include "server_editor.h"
#include "ftp_replies.h"
#include "path_utils.h"
#include "setting_labels.h"
#include "text_utils.h"
#include "translation.h"

static const size_t TEXT_MAX = 100;
static const size_t PORT_LENGTH_MAX = 5;

enum ServerField
{
    SERVER_NAME,
    SERVER_HOST,
    SERVER_PORT,
    SERVER_USER,
    SERVER_PASSWORD,
    SERVER_PASSIVE,
    SERVER_REMOTE_FOLDER,
    SERVER_LOCAL_FOLDER,
    SERVER_CONNECT
};

ServerEditor::ServerEditor(const ServerEditorParts &parts) : m_menus(parts.menus), m_keyboard(parts.keyboard), m_files(parts.files)
{
}

static void add_fields(const RemoteServer &server, SettingLabels &labels)
{
    labels.Add(Say("Address: %1", server.host));
    labels.Add(FormatText(Translated("Port: %d"), server.port));
    labels.Add(Say("User: %1", server.user.empty() ? Translated("anonymous") : server.user));
    labels.Add(Say("Password: %1", std::string(server.password.size(), '*')), !server.user.empty());
    labels.AddSwitch("Passive mode", server.is_passive);
    labels.Add(Say("Folder there: %1", server.remote_folder.empty() ? Translated("the first") : server.remote_folder));
    labels.Add(Say("Folder here: %1...", server.local_folder.empty() ? Translated("any") : ShownPath(server.local_folder)));
}

void ServerEditor::Edit(RemoteServer &server)
{
    int field = SERVER_NAME;
    while (field >= 0)
    {
        SettingLabels labels;
        labels.Add(Say("Name: %1", server.name));
        add_fields(server, labels);
        field = labels.Run(m_menus, L"FTP server", field, MENU_FOOTER_SUBMENU);
        Change(field, server);
    }
}

bool ServerEditor::AskConnection(RemoteServer &server)
{
    int field = server.host.empty() ? SERVER_HOST : SERVER_CONNECT;
    while (field >= 0)
    {
        SettingLabels labels;
        add_fields(server, labels);
        labels.Add("Connect", !server.host.empty());
        // Without the name everything is one up
        const int item = labels.Run(m_menus, L"Quick connect", field - SERVER_HOST, MENU_FOOTER_SUBMENU);
        field = (item < 0) ? item : item + SERVER_HOST;
        if (field == SERVER_CONNECT)
        {
            return true;
        }
        Change(field, server);
    }
    return false;
}

void ServerEditor::Change(int field, RemoteServer &server)
{
    switch (field)
    {
    case SERVER_NAME:
        AskText("Name", server.name);
        break;
    case SERVER_HOST:
        AskHost(server.host);
        break;
    case SERVER_PORT:
        AskPort(server.port);
        break;
    case SERVER_USER:
        AskText("User, empty for anonymous", server.user);
        break;
    case SERVER_PASSWORD:
        AskPassword(server.password);
        break;
    case SERVER_PASSIVE:
        server.is_passive = !server.is_passive;
        break;
    case SERVER_REMOTE_FOLDER:
        if (AskText("Folder to open there, empty for the first", server.remote_folder) && !server.remote_folder.empty())
        {
            server.remote_folder = ResolveFtpPath("/", server.remote_folder);
        }
        break;
    case SERVER_LOCAL_FOLDER:
        AskLocalFolder(server.local_folder);
        break;
    default:
        break;
    }
}

bool ServerEditor::AskText(const std::string &title, std::string &text)
{
    const KeyboardRequest request = {title, text, TEXT_MAX, false};
    if (!m_keyboard.Run(request, text))
    {
        return false;
    }
    text = Trim(text);
    return true;
}

// A server has to have one
void ServerEditor::AskHost(std::string &host)
{
    std::string typed = host;
    if (AskText("Address or name on the network", typed) && !typed.empty())
    {
        host = typed;
    }
}

// It can start or end with a space
void ServerEditor::AskPassword(std::string &password)
{
    const KeyboardRequest request = {"Password", password, TEXT_MAX, false};
    m_keyboard.Run(request, password);
}

void ServerEditor::AskPort(int &port)
{
    const KeyboardRequest request = {"Port, usually 21", FormatText("%d", port), PORT_LENGTH_MAX, false};
    std::string typed;
    if (m_keyboard.Run(request, typed))
    {
        port = ParseInt(Trim(typed), port, 1, 65535);
    }
}

void ServerEditor::AskLocalFolder(std::string &folder)
{
    enum
    {
        CHOICE_FOLDER,
        CHOICE_ANY
    };
    SettingLabels labels;
    labels.Add("Choose a folder...");
    labels.Add("Any");
    const int choice = labels.Run(m_menus, L"Folder here", CHOICE_FOLDER, MENU_FOOTER_SUBMENU);
    if (choice == CHOICE_FOLDER)
    {
        const FileQuestion question = {"Folder to open here", NULL, folder};
        m_files.Run(question, folder);
    }
    else if (choice == CHOICE_ANY)
    {
        folder.erase();
    }
}
