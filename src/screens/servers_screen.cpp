#include "servers_screen.h"
#include "list_panels.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "server_finder.h"
#include "setting_labels.h"
#include "text_utils.h"
#include "translation.h"

ServersScreen::ServersScreen(const ServersParts &parts)
    : m_ui(parts.files.tools.ui), m_input(parts.files.tools.input), m_dialogs(parts.files.tools.dialogs), m_menus(parts.files.menus),
      m_screen(parts.files.screen), m_config(parts.config), m_editor(ServerEditorParts{parts.files.menus, parts.files.keyboard, parts.file_picker}),
      m_log(parts.files.tools, parts.files.menus, m_messages), m_client(m_messages), m_browser(parts.files, m_client, m_log), m_layout(&g_Layout480),
      m_open(false)
{
}

void ServersScreen::Configure(const Layout *layout)
{
    m_layout = layout;
    m_log.Configure(layout);
    m_browser.Configure(layout);
}

void ServersScreen::Run()
{
    Screen *const behind = m_screen.Shown();
    m_screen.Show(this);
    m_open = true;
    ShowServers(0);
    Find();
    m_input.WaitForRelease();
    while (m_open)
    {
        m_list.Prepare(ListPanelArea(m_ui, *m_layout));
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
    }
    m_input.WaitForRelease();
    m_screen.Show(behind);
}

void ServersScreen::Find()
{
    ServerFinder finder;
    m_dialogs.RunProgress(finder, "Looking for other Xboxes");
    m_found = finder.Servers();
    ShowServers(m_list.Selected());
}

void ServersScreen::FindAgain()
{
    Find();
    if (m_found.empty())
    {
        m_dialogs.Tell("Other Xboxes", "None answered. They only do if finding them is on in their FTP server settings.");
    }
}

void ServersScreen::ShowServers(int selected)
{
    const std::vector<RemoteServer> &saved = m_config.Config().Servers();
    m_servers = saved;
    for (size_t i = 0; i < m_found.size(); i++)
    {
        bool is_saved = false;
        for (size_t j = 0; j < saved.size(); j++)
        {
            is_saved = is_saved || (saved[j].host == m_found[i].host && saved[j].port == m_found[i].port);
        }
        if (!is_saved)
        {
            m_servers.push_back(m_found[i]);
        }
    }
    m_list.Reset((int)m_servers.size(), selected);
}

void ServersScreen::Save(const std::vector<RemoteServer> &servers)
{
    std::string problem;
    m_config.Config().SetServers(servers);
    if (!m_config.Save(problem))
    {
        m_dialogs.TellError(problem);
    }
}

void ServersScreen::HandleButtons()
{
    const int buttons = m_input.DigitalButtons();
    const int analog = m_input.AnalogButton();
    const int other_buttons = buttons & (XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_START);
    m_list.HandleDirections(buttons, ListPanelArea(m_ui, *m_layout));
    if (analog < 0 && other_buttons == 0)
    {
        return;
    }
    m_input.WaitForRelease();
    if ((other_buttons & XINPUT_GAMEPAD_BACK) || analog == XINPUT_GAMEPAD_B)
    {
        m_open = false;
    }
    else if (other_buttons & XINPUT_GAMEPAD_START || analog == XINPUT_GAMEPAD_WHITE)
    {
        ShowMenu();
    }
    else if (analog == XINPUT_GAMEPAD_A && !m_servers.empty())
    {
        Connect(Selected());
    }
    else if (analog == XINPUT_GAMEPAD_X)
    {
        QuickConnect();
    }
}

void ServersScreen::ShowMenu()
{
    enum
    {
        SERVERS_CONNECT,
        SERVERS_QUICK,
        SERVERS_NEW,
        SERVERS_EDIT,
        SERVERS_DELETE,
        SERVERS_FIND,
        SERVERS_LOG
    };
    const bool has_server = !m_servers.empty();
    const bool is_found = has_server && IsFound();
    SettingLabels labels;
    labels.Add("Connect", has_server);
    labels.Add("Quick connect...");
    labels.Add("New server...");
    labels.Add(is_found ? Translated("Save it...") : Translated("Change it..."), has_server);
    labels.Add("Delete it...", has_server && !is_found);
    labels.Add("Look for other Xboxes");
    labels.Add("Log...");
    switch (labels.Run(m_menus, L"FTP servers", has_server ? SERVERS_CONNECT : SERVERS_QUICK, MENU_FOOTER_TOP_LEVEL))
    {
    case SERVERS_CONNECT:
        Connect(Selected());
        break;
    case SERVERS_QUICK:
        QuickConnect();
        break;
    case SERVERS_NEW:
        AddServer(RemoteServer());
        break;
    case SERVERS_EDIT:
        EditSelected();
        break;
    case SERVERS_DELETE:
        DeleteSelected();
        break;
    case SERVERS_FIND:
        FindAgain();
        break;
    case SERVERS_LOG:
        ShowLog();
        break;
    default:
        break;
    }
}

void ServersScreen::Connect(const RemoteServer &server)
{
    FtpConnect task(m_client, server);
    m_dialogs.RunProgress(task, Say("Connecting to %1", server.name));
    if (!task.Error().empty())
    {
        m_dialogs.TellError(task.Error());
    }
    else if (!task.IsCancelled())
    {
        m_screen.Show(&m_browser);
        m_browser.Run(task.Folder());
        m_screen.Show(this);
    }
    m_client.Disconnect();
}

void ServersScreen::QuickConnect()
{
    if (m_editor.AskConnection(m_quick))
    {
        m_quick.name = m_quick.host;
        Connect(m_quick);
    }
}

void ServersScreen::AddServer(const RemoteServer &start)
{
    RemoteServer server = start;
    if (server.host.empty() && (!m_editor.AskText("Address or name on the network", server.host) || server.host.empty()))
    {
        return;
    }
    std::vector<RemoteServer> servers = m_config.Config().Servers();
    server.name = server.name.empty() ? server.host : server.name;
    m_editor.Edit(server);
    server.name = FreeServerName(servers, server.name.empty() ? server.host : server.name);
    servers.push_back(server);
    Save(servers);
    ShowServers((int)servers.size() - 1);
}

void ServersScreen::EditSelected()
{
    if (IsFound())
    {
        AddServer(Selected());
        return;
    }
    const int selected = m_list.Selected();
    std::vector<RemoteServer> servers = m_config.Config().Servers();
    RemoteServer server = servers[selected];
    m_editor.Edit(server);
    if (server == servers[selected])
    {
        return;
    }
    server.name = server.name.empty() ? server.host : server.name;
    servers[selected] = server;
    Save(servers);
    ShowServers(selected);
}

void ServersScreen::DeleteSelected()
{
    const int selected = m_list.Selected();
    if (m_dialogs.Ask("Delete it", Say("Forget %1?", Selected().name), "Delete"))
    {
        std::vector<RemoteServer> servers = m_config.Config().Servers();
        servers.erase(servers.begin() + selected);
        Save(servers);
        ShowServers(selected);
    }
}

void ServersScreen::ShowLog()
{
    m_screen.Show(&m_log);
    m_log.Run();
    m_screen.Show(this);
}

void ServersScreen::Draw()
{
    DrawScreenFrame(m_ui, *m_layout, "FTP servers", L"A: connect   X: quick connect   B: back   Start: menu");
    DrawList();
    DrawDetails();
    DrawScreenStatus(m_ui, *m_layout, FormatText(Translated("%d saved, %d found"), (int)SavedCount(), (int)m_found.size()));
}

void ServersScreen::DrawList()
{
    const ListArea area = ListPanelArea(m_ui, *m_layout);
    DrawScreenPanel(m_ui, *m_layout, ListPanelBox(*m_layout), L"Servers", COLOR_WHITE);
    if (m_servers.empty())
    {
        DrawEmptyList(m_ui, *m_layout);
        return;
    }
    m_list.DrawBar(m_ui, area, m_ui.GetTheme().selection);
    for (int i = m_list.FirstVisible(); i < m_list.EndVisible(area); i++)
    {
        const Color color = (i == m_list.Selected()) ? COLOR_YELLOW : ((size_t)i >= SavedCount()) ? COLOR_LIGHT_GREY : COLOR_WHITE;
        DrawListRow(m_ui, *m_layout, i - m_list.FirstVisible(), m_servers[i].name, L"", color);
    }
    m_list.DrawScrollBar(m_ui, area);
}

void ServersScreen::DrawDetails()
{
    DrawScreenPanel(m_ui, *m_layout, DetailPanelBox(*m_layout), L"Server", COLOR_WHITE);
    if (m_servers.empty())
    {
        return;
    }
    const RemoteServer &server = Selected();
    const std::string lines[] = {server.host + FormatText(":%d", server.port),
                                 Say("User %1", server.user.empty() ? std::string(Translated("anonymous")) : server.user),
                                 IsFound() ? Translated("Found, not saved") : Translated("Saved"),
                                 server.remote_folder,
                                 ShownPath(server.local_folder)};
    int top = DetailPanelTop(*m_layout);
    for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); i++)
    {
        DrawDetailLine(m_ui, *m_layout, lines[i], top, COLOR_LIGHT_GREY);
        top += m_layout->dialog_line_height;
    }
}
