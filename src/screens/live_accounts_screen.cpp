#include "live_accounts_screen.h"
#include "array_length.h"
#include "list_panels.h"
#include "screen_frame.h"
#include "text_utils.h"
#include "translation.h"

LiveAccountsScreen::LiveAccountsScreen(const LiveAccountsParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_layout(&g_Layout480), m_store(parts.drives),
      m_locations(parts.drives), m_readable(true), m_open(false)
{
}

void LiveAccountsScreen::Configure(const Layout *layout)
{
    m_layout = layout;
}

void LiveAccountsScreen::Run()
{
    m_open = true;
    m_locations.Reset();
    Reload();
    m_input.WaitForRelease();
    while (m_open)
    {
        if (m_locations.Watch())
        {
            Reload();
        }
        m_list.Prepare(ListPanelArea(m_ui, *m_layout));
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
    }
    m_input.WaitForRelease();
    m_accounts.clear();
}

void LiveAccountsScreen::Reload()
{
    m_readable = m_store.Read(m_locations.Shown().letter, m_accounts);
    m_list.Reset((int)m_accounts.size(), m_list.Selected());
}

void LiveAccountsScreen::HandleButtons()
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
    else if ((other_buttons & XINPUT_GAMEPAD_START) || analog == XINPUT_GAMEPAD_A)
    {
        ShowMenu();
    }
    else if (analog == XINPUT_GAMEPAD_LEFT_TRIGGER || analog == XINPUT_GAMEPAD_RIGHT_TRIGGER)
    {
        m_locations.Step(analog == XINPUT_GAMEPAD_LEFT_TRIGGER ? -1 : 1);
        Reload();
    }
}

void LiveAccountsScreen::ShowMenu()
{
    enum
    {
        MENU_COPY,
        MENU_DELETE,
        MENU_REFRESH,
        MENU_CLOSE
    };
    static const LPCWSTR labels[] = {L"Copy to...", L"Delete...", L"Read the accounts again", L"Close the accounts"};
    const bool is_there = !m_accounts.empty();
    const bool enabled[] = {is_there, is_there, true, true};
    const std::wstring title = Widen(is_there ? m_accounts[m_list.Selected()].Gamertag() : Translated("Xbox Live accounts"));
    const MenuRequest menu = {title.c_str(), labels, enabled, ArrayLength(labels), is_there ? MENU_COPY : MENU_REFRESH, MENU_FOOTER_TOP_LEVEL, NULL};
    switch (m_menus.Run(menu))
    {
    case MENU_COPY:
        Copy();
        break;
    case MENU_DELETE:
        Delete();
        break;
    case MENU_REFRESH:
        Reload();
        break;
    case MENU_CLOSE:
        m_open = false;
        break;
    default:
        break;
    }
}

bool LiveAccountsScreen::ConfirmReplacing(const SaveLocation &target, const LiveAccount &account)
{
    std::vector<LiveAccount> there;
    m_store.Read(target.letter, there);
    for (size_t i = 0; i < there.size(); i++)
    {
        const bool same = there[i].IsSame(account);
        if (same || !target.IsHardDisk())
        {
            const std::string question = same ? Say("This account is already on %1. Replace it?", target.Phrase())
                                              : Say("There is room for one account on %1. Replace %2?", target.Phrase(), there[i].Gamertag());
            return m_dialogs.Ask("Replace", question, "Replace");
        }
    }
    return true;
}

void LiveAccountsScreen::Copy()
{
    const LiveAccount account = m_accounts[m_list.Selected()];
    const std::vector<SaveLocation> &locations = m_locations.All();
    if (locations.size() < 2)
    {
        m_dialogs.TellError("There is nowhere to copy it. Insert a memory unit in a controller first.");
        return;
    }
    const std::vector<std::string> notes(locations.size());
    const std::vector<int> allowed(locations.size(), 1);
    const int choice = m_locations.AskOther(m_menus, L"Copy the account to", notes, allowed);
    if (choice < 0)
    {
        return;
    }
    const SaveLocation target = locations[choice];
    if (!ConfirmReplacing(target, account))
    {
        return;
    }
    const std::string problem = m_locations.HaveChanged() ? DRIVES_CHANGED_PROBLEM : m_store.Add(target.letter, account);
    if (!problem.empty())
    {
        m_dialogs.TellError(problem);
    }
    else
    {
        m_dialogs.Tell("Xbox Live accounts", Say("%1 was copied to %2.", account.Gamertag(), target.Phrase()));
    }
    Reload();
}

void LiveAccountsScreen::Delete()
{
    const LiveAccount account = m_accounts[m_list.Selected()];
    const SaveLocation where = m_locations.Shown();
    const std::string question = Say("Delete %1 from %2? Without a copy somewhere else, it can't be brought back.", account.Gamertag(), where.Phrase());
    if (!m_dialogs.Ask("Delete", question, "Delete"))
    {
        return;
    }
    const std::string problem = m_locations.HaveChanged() ? DRIVES_CHANGED_PROBLEM : m_store.Remove(where.letter, account);
    if (!problem.empty())
    {
        m_dialogs.TellError(problem);
    }
    Reload();
}

void LiveAccountsScreen::Draw()
{
    const bool several = m_locations.All().size() > 1;
    DrawScreenFrame(m_ui, *m_layout, "Xbox Live accounts", several ? L"A: menu   B: back   LT/RT: drive   Back: exit" : L"A: menu   B: back   Back: exit");
    DrawList();
    DrawDetails();
    const SaveLocation &shown = m_locations.Shown();
    const int count = (int)m_accounts.size();
    const std::string status = FormatText(Translated("%s: %d of %d accounts"), shown.name.c_str(), count, shown.IsHardDisk() ? HARD_DISK_ACCOUNTS_MAX : 1);
    DrawScreenStatus(m_ui, *m_layout, m_readable ? status : Say("%1 can't be read", shown.name), m_readable ? COLOR_WHITE : COLOR_WARNING);
}

void LiveAccountsScreen::DrawList()
{
    const ListArea area = ListPanelArea(m_ui, *m_layout);
    DrawScreenPanel(m_ui, *m_layout, ListPanelBox(*m_layout), Widen(m_locations.Shown().name), COLOR_WHITE);
    if (m_accounts.empty())
    {
        DrawEmptyList(m_ui, *m_layout);
        return;
    }
    m_list.DrawBar(m_ui, area, m_ui.GetTheme().selection);
    for (int i = m_list.FirstVisible(); i < m_list.EndVisible(area); i++)
    {
        DrawListRow(m_ui, *m_layout, i - m_list.FirstVisible(), m_accounts[i].Gamertag(), L"", i == m_list.Selected() ? COLOR_YELLOW : COLOR_WHITE);
    }
    m_list.DrawScrollBar(m_ui, area);
}

void LiveAccountsScreen::DrawDetails()
{
    DrawScreenPanel(m_ui, *m_layout, DetailPanelBox(*m_layout), L"Account", COLOR_WHITE);
    if (m_accounts.empty())
    {
        return;
    }
    const LiveAccount &account = m_accounts[m_list.Selected()];
    const int top = DetailPanelTop(*m_layout);
    DrawDetailLine(m_ui, *m_layout, account.Gamertag(), top, COLOR_LIGHT_GREY);
    DrawDetailLine(m_ui,
                   *m_layout,
                   account.AsksForPasscode() ? Translated("Has a passcode") : Translated("No passcode"),
                   top + m_layout->dialog_line_height,
                   COLOR_LIGHT_GREY);
}
