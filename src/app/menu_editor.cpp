#include "menu_editor.h"
#include "menu_action.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"

MenuEditor::MenuEditor(const MenuEditorParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_entries(parts.entries), m_home(parts.home),
      m_config(parts.config), m_library(parts.library)
{
}

enum EditItem
{
    EDIT_CHANGE,
    EDIT_MOVE,
    EDIT_REMOVE,
    EDIT_ADD_ITEM,
    EDIT_ADD_LIST,
    EDIT_COUNT
};

void MenuEditor::Run(const MenuEntry *entry)
{
    static const LPCWSTR labels[EDIT_COUNT] = {L"Change it...", L"Move it...", L"Remove it...", L"Add an entry...", L"Add a list..."};
    const bool is_written = entry != NULL && entry->in_config;
    const bool enabled[EDIT_COUNT] = {entry != NULL, is_written && !m_home.OpenList().IsShownSorted(), is_written, true, true};
    const std::wstring title = Widen(entry != NULL ? entry->text : Translated("Menu"));
    const MenuRequest menu = {title.c_str(), labels, enabled, EDIT_COUNT, entry != NULL ? EDIT_CHANGE : EDIT_ADD_ITEM, MENU_FOOTER_SUBMENU, NULL};

    switch (m_menus.Run(menu))
    {
    case EDIT_CHANGE:
        Change(*entry);
        break;
    case EDIT_MOVE:
        Move(*entry);
        break;
    case EDIT_REMOVE:
        Remove(*entry);
        break;
    case EDIT_ADD_ITEM:
        AddItem();
        break;
    case EDIT_ADD_LIST:
        AddList();
        break;
    default:
        break;
    }
}

void MenuEditor::Change(const MenuEntry &entry)
{
    MenuEntry changed = entry;
    m_entries.Run(changed);
    if (HasSameSettings(changed, entry))
    {
        return;
    }
    if (entry.in_config)
    {
        m_config.Config().ChangeEntry(changed);
        ShowAndSave(entry.place);
        return;
    }
    if (changed.action == entry.action)
    {
        changed.action = ConfigPath(entry.action);
    }
    Add(changed);
}

void MenuEditor::Move(const MenuEntry &entry)
{
    const int steps = AskSteps();
    if (steps == 0)
    {
        ShowChanges();
        return;
    }
    m_config.Config().MoveEntry(entry, steps);
    std::vector<int> place = entry.place;
    place[place.size() - 1] += steps;
    ShowAndSave(place);
}

int MenuEditor::AskSteps()
{
    DpadRepeat repeat;
    int steps = 0;
    m_home.SetHint(L"Up/Down: move it   A: done   B: cancel");
    m_input.WaitForRelease();
    int button = -1;
    while (button != XINPUT_GAMEPAD_A && button != XINPUT_GAMEPAD_B)
    {
        m_home.Update();
        m_ui.BeginFrame();
        m_home.Draw();
        m_ui.EndFrame();
        m_input.Read();
        const int digital = m_input.DigitalButtons();
        steps += m_home.MoveSelected(repeat.Step((digital & XINPUT_GAMEPAD_DPAD_UP) ? -1 : (digital & XINPUT_GAMEPAD_DPAD_DOWN) ? 1 : 0));
        button = m_input.AnalogButton();
    }
    m_input.WaitForRelease();
    m_home.SetHint(NULL);
    return (button == XINPUT_GAMEPAD_A) ? steps : 0;
}

void MenuEditor::Remove(const MenuEntry &entry)
{
    const bool stays = !entry.is_list && m_library.IsFound(m_home.OpenList(), entry.action);
    const bool is_xbe = ParseMenuAction(entry.action) == ACTION_LAUNCH_XBE;
    const std::string name = Translated(entry.text);
    std::string question = Say(is_xbe ? "Remove %1 from the menu? Its files stay." : "Remove %1 from the menu?", name);
    if (stays)
    {
        question = Say("Forget what was changed about %1? It stays in the menu, because it's in one of this list's folders with games.", name);
    }
    else if (entry.is_list)
    {
        question = Say("Remove %1 and everything in it from the menu? The files stay.", name);
    }
    if (m_dialogs.Ask("Remove it", question, "Remove"))
    {
        Drop(entry);
    }
}

void MenuEditor::Drop(const MenuEntry &entry)
{
    m_config.Config().RemoveEntry(entry);
    ShowAndSave(std::vector<int>());
}

void MenuEditor::AddItem()
{
    MenuEntry item;
    if (m_entries.AskItem(item))
    {
        Add(item);
    }
}

void MenuEditor::AddList()
{
    MenuEntry list;
    list.is_list = true;
    if (m_entries.AskName(list.text))
    {
        m_entries.Run(list);
        Add(list);
    }
}

void MenuEditor::Add(const MenuEntry &entry)
{
    ShowAndSave(m_config.Config().AddEntry(m_home.OpenList(), entry));
}

void MenuEditor::ShowAndSave(const std::vector<int> &place)
{
    ShowChanges();
    m_home.Select(place);
    std::string problem;
    if (!m_config.Save(problem))
    {
        m_dialogs.TellError(problem);
    }
}

void MenuEditor::ShowChanges()
{
    for (int level = 0; level < m_home.LevelCount(); level++)
    {
        if (m_home.ListAt(level).in_config)
        {
            const MenuEntry list = FindMenuList(m_config.Config().Menu(), m_home.ListAt(level).place);
            m_home.Refill(level, list, m_library.Entries(list));
        }
    }
}
