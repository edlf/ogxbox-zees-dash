#include "saves_screen.h"
#include "files.h"
#include "list_panels.h"
#include "path_utils.h"
#include "save_meta.h"
#include "screen_frame.h"
#include "text_utils.h"
#include "translation.h"

// Scrolling doesn't wait for the disk
static const DWORD PICTURE_DELAY_MS = 150;

SavesScreen::SavesScreen(const SavesParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_drives(parts.drives), m_layout(&g_Layout480),
      m_locations(parts.drives), m_free_blocks(0), m_in_game(false), m_open(false), m_selection_tick(0), m_picture_loaded(false)
{
}

void SavesScreen::Configure(const Layout *layout)
{
    m_layout = layout;
}

void SavesScreen::Run(const std::string &title_id)
{
    m_open = true;
    m_in_game = false;
    m_games.clear();
    m_locations.Reset();
    Reload();
    for (size_t i = 0; i < m_games.size() && !title_id.empty(); i++)
    {
        if (EqualsIgnoreCase(m_games[i].title_id, title_id))
        {
            m_game_list.Reset((int)m_games.size(), (int)i);
            OpenSelected();
        }
    }
    m_input.WaitForRelease();
    while (m_open)
    {
        if (m_locations.Watch())
        {
            m_in_game = false;
            Reload();
        }
        OpenList().Prepare(ListPanelArea(m_ui, *m_layout));
        UpdatePicture();
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
    }
    m_input.WaitForRelease();
    m_picture.Clear();
    m_games.clear();
}

void SavesScreen::SwitchLocation(int step)
{
    if (m_locations.Step(step))
    {
        m_in_game = false;
        m_games.clear();
        Reload();
    }
}

void SavesScreen::Reload()
{
    const SavedGame *game = SelectedGame();
    const std::string title_id = (game != NULL) ? game->title_id : "";
    const int old_game = m_game_list.Selected();
    const int old_item = m_item_list.Selected();

    SaveScan scan(m_locations.Shown());
    m_dialogs.RunProgress(scan, "Reading saved games");
    m_games = scan.Games();
    m_free_blocks = FreeBlocks(m_locations.Shown());

    int selected = -1;
    for (size_t i = 0; i < m_games.size(); i++)
    {
        selected = (m_games[i].title_id == title_id) ? (int)i : selected;
    }
    m_in_game = m_in_game && selected >= 0 && !m_games[selected].items.empty();
    m_game_list.Reset((int)m_games.size(), selected >= 0 ? selected : old_game);
    m_item_list.Reset(m_in_game ? (int)m_games[selected].items.size() : 0, old_item);
    ForgetPicture();
}

const SavedGame *SavesScreen::SelectedGame() const
{
    return m_games.empty() ? NULL : &m_games[m_game_list.Selected()];
}

const SavedItem *SavesScreen::SelectedItem() const
{
    return (m_in_game && SelectedGame() != NULL) ? &SelectedGame()->items[m_item_list.Selected()] : NULL;
}

unsigned long long SavesScreen::FreeBlocks(const SaveLocation &location) const
{
    return m_drives.Space(location.letter).free / SAVE_BLOCK_SIZE;
}

void SavesScreen::ForgetPicture()
{
    m_selection_tick = GetTickCount();
    m_picture_loaded = false;
}

void SavesScreen::UpdatePicture()
{
    if (m_picture_loaded || GetTickCount() - m_selection_tick < PICTURE_DELAY_MS)
    {
        return;
    }
    m_picture_loaded = true;
    m_picture.Clear();
    if (SelectedItem() != NULL)
    {
        m_picture.LoadFile(m_ui.Device(), SelectedItem()->picture);
    }
    if (m_picture.IsEmpty() && SelectedGame() != NULL)
    {
        m_picture.LoadFile(m_ui.Device(), SelectedGame()->picture);
    }
}

void SavesScreen::HandleButtons()
{
    const int buttons = m_input.DigitalButtons();
    const int analog = m_input.AnalogButton();
    const int other_buttons = buttons & (XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_START);
    if (OpenList().HandleDirections(buttons, ListPanelArea(m_ui, *m_layout)))
    {
        ForgetPicture();
    }
    if (analog < 0 && other_buttons == 0)
    {
        return;
    }
    m_input.WaitForRelease();
    if (other_buttons & XINPUT_GAMEPAD_BACK)
    {
        m_open = false;
    }
    else if (other_buttons & XINPUT_GAMEPAD_START)
    {
        ShowMenu();
    }
    else if (analog == XINPUT_GAMEPAD_A)
    {
        OpenSelected();
    }
    else if (analog == XINPUT_GAMEPAD_B)
    {
        GoBack();
    }
    else if (analog == XINPUT_GAMEPAD_LEFT_TRIGGER || analog == XINPUT_GAMEPAD_RIGHT_TRIGGER)
    {
        SwitchLocation(analog == XINPUT_GAMEPAD_LEFT_TRIGGER ? -1 : 1);
    }
}

void SavesScreen::OpenSelected()
{
    if (m_in_game)
    {
        ShowMenu();
        return;
    }
    const SavedGame *game = SelectedGame();
    if (game != NULL && !game->items.empty())
    {
        m_in_game = true;
        m_item_list.Reset((int)game->items.size(), 0);
        ForgetPicture();
    }
}

void SavesScreen::GoBack()
{
    m_open = m_in_game;
    m_in_game = false;
    ForgetPicture();
}

enum SavesMenuItem
{
    SAVES_MENU_COPY,
    SAVES_MENU_MOVE,
    SAVES_MENU_DELETE,
    SAVES_MENU_REFRESH,
    SAVES_MENU_CLOSE,
    SAVES_MENU_COUNT
};

void SavesScreen::ShowMenu()
{
    static const LPCWSTR labels[SAVES_MENU_COUNT] = {
        L"Copy to...",
        L"Move to...",
        L"Delete...",
        L"Read the saved games again",
        L"Close the saved games",
    };
    const SavedItem *item = SelectedItem();
    const bool can_copy = item != NULL && item->can_copy;
    const bool enabled[SAVES_MENU_COUNT] = {can_copy, can_copy, SelectedGame() != NULL, true, true};
    const std::wstring title = Widen(item != NULL ? item->name : SelectedGame() != NULL ? SelectedGame()->name : Translated("Saved games"));
    const int initial = can_copy ? SAVES_MENU_COPY : (SelectedGame() != NULL) ? SAVES_MENU_DELETE : SAVES_MENU_REFRESH;
    const MenuRequest menu = {title.c_str(), labels, enabled, SAVES_MENU_COUNT, initial, MENU_FOOTER_TOP_LEVEL, NULL};
    switch (m_menus.Run(menu))
    {
    case SAVES_MENU_COPY:
        CopyOrMove(false);
        break;
    case SAVES_MENU_MOVE:
        CopyOrMove(true);
        break;
    case SAVES_MENU_DELETE:
        Delete();
        break;
    case SAVES_MENU_REFRESH:
        Reload();
        break;
    case SAVES_MENU_CLOSE:
        m_open = false;
        break;
    default:
        break;
    }
}

int SavesScreen::AskTarget(const std::vector<unsigned int> &blocks_needed)
{
    const std::vector<SaveLocation> &locations = m_locations.All();
    std::vector<std::string> notes;
    std::vector<int> fits;
    bool fits_somewhere = false;
    for (size_t i = 0; i < locations.size(); i++)
    {
        const unsigned long long free = FreeBlocks(locations[i]);
        notes.push_back(Say(", %1 free", DescribeBlocks(free)));
        fits.push_back(blocks_needed[i] <= free ? 1 : 0);
        fits_somewhere = fits_somewhere || (fits[i] != 0 && (int)i != m_locations.ShownIndex());
    }
    if (locations.size() < 2)
    {
        m_dialogs.TellError("There is nowhere to put it. Insert a memory unit in a controller first.");
        return -1;
    }
    if (!fits_somewhere)
    {
        m_dialogs.TellError("There isn't enough free space for it.");
        return -1;
    }
    return m_locations.AskOther(m_menus, L"Put the save on", notes, fits);
}

bool SavesScreen::ConfirmReplacing(const SaveCopyPlan &plan, const std::string &where)
{
    const char *question = plan.keeps_old
                               ? "This save is already on %1. Delete that one and put this one in its place?"
                               : "This save is already on %1, without room for both. That one is deleted first, and doesn't come back if you cancel.";
    return m_dialogs.Ask("Replace", Say(question, where), "Replace");
}

void SavesScreen::CopyOrMove(bool move)
{
    const SavedItem save = *SelectedItem();
    std::vector<SaveCopyPlan> plans;
    std::vector<unsigned int> blocks;
    for (size_t i = 0; i < m_locations.All().size(); i++)
    {
        plans.push_back(PlanSaveCopy(*SelectedGame(), save, m_locations.All()[i]));
        blocks.push_back(plans.back().ExtraBlocks());
    }
    const int target = AskTarget(blocks);
    if (target < 0)
    {
        return;
    }
    const std::string where = m_locations.All()[target].Phrase();
    SaveCopyPlan &plan = plans[target];
    plan.keeps_old = plan.replaces && plan.blocks <= FreeBlocks(m_locations.All()[target]);
    if ((plan.replaces && !ConfirmReplacing(plan, where)) || !AreUnitsTheSame())
    {
        return;
    }
    SaveCopyJob job(plan, move);
    m_dialogs.RunProgress(job, Say(move ? "Moving %1" : "Copying %1", save.name));
    if (!job.Error().empty())
    {
        m_dialogs.TellError(job.Error());
    }
    else if (job.IsDone())
    {
        m_dialogs.Tell("Saved games", Say(move ? "%1 was moved to %2." : "%1 was copied to %2.", save.name, where));
    }
    Reload();
}

bool SavesScreen::AreUnitsTheSame() const
{
    if (m_locations.HaveChanged())
    {
        m_dialogs.TellError(DRIVES_CHANGED_PROBLEM);
        return false;
    }
    return true;
}

// Asks, and says what to delete
bool SavesScreen::ConfirmDeleting(std::vector<std::string> &folders)
{
    const SavedGame &game = *SelectedGame();
    const SavedItem *item = SelectedItem();
    if (item != NULL)
    {
        folders.push_back(item->folder);
        return m_dialogs.Ask("Delete", Say("Delete %1 (%2)? This can't be undone.", item->name, DescribeBlocks(item->blocks)), "Delete");
    }
    std::string question = Say("Delete all saved games of %1 (%2)?", game.name, DescribeBlocks(game.blocks));
    if (FolderExists(game.folder))
    {
        folders.push_back(game.folder);
    }
    if (!game.data_folder.empty() && FolderExists(game.data_folder))
    {
        folders.push_back(game.data_folder);
        question += std::string(" ") + Translated("Its downloads and other data on the hard disk go too.");
    }
    return m_dialogs.Ask("Delete", Say("%1 This can't be undone.", question), "Delete");
}

void SavesScreen::Delete()
{
    std::vector<std::string> folders;
    if (!ConfirmDeleting(folders) || !AreUnitsTheSame())
    {
        return;
    }
    FileJob job(FileJob::REMOVE, folders, "");
    job.ForbidCancel();
    m_dialogs.RunProgress(job, "Deleting");
    if (!job.Error().empty())
    {
        m_dialogs.TellError(job.Error());
    }
    Reload();
}

void SavesScreen::Draw()
{
    const bool several = m_locations.All().size() > 1;
    DrawScreenFrame(
        m_ui, *m_layout, "Saved games", several ? L"A: open  B: back  LT/RT: drive  Start: menu  Back: exit" : L"A: open   B: back   Start: menu   Back: exit");
    DrawList();
    DrawDetails();
    const std::string status = Say("%1: %2 free", m_locations.Shown().name, DescribeBlocks(m_free_blocks));
    DrawScreenStatus(m_ui, *m_layout, status);
}

void SavesScreen::DrawList()
{
    const ListArea area = ListPanelArea(m_ui, *m_layout);
    const ListView &list = OpenList();
    const std::string title = m_in_game ? SelectedGame()->name : m_locations.Shown().name;
    DrawScreenPanel(m_ui, *m_layout, ListPanelBox(*m_layout), Widen(title), COLOR_WHITE);
    if (m_games.empty())
    {
        DrawEmptyList(m_ui, *m_layout);
        return;
    }
    list.DrawBar(m_ui, area, m_ui.GetTheme().selection);
    for (int i = list.FirstVisible(); i < list.EndVisible(area); i++)
    {
        const bool opens = !m_in_game && !m_games[i].items.empty();
        const std::string &name = m_in_game ? SelectedGame()->items[i].name : m_games[i].name;
        DrawListRow(m_ui, *m_layout, i - list.FirstVisible(), name, opens ? L">" : L"", i == list.Selected() ? COLOR_YELLOW : COLOR_WHITE);
    }
    list.DrawScrollBar(m_ui, area);
}

void SavesScreen::DrawDetails()
{
    const SavedItem *item = SelectedItem();
    const wchar_t *title = (item == NULL) ? L"Title" : item->is_download ? L"Download" : L"Saved game";
    DrawScreenPanel(m_ui, *m_layout, DetailPanelBox(*m_layout), title, COLOR_WHITE);
    if (SelectedGame() == NULL)
    {
        return;
    }
    const int top = DrawDetailPicture(m_ui, *m_layout, m_picture);
    if (item != NULL)
    {
        DrawItemDetails(*item, top);
    }
    else
    {
        DrawGameDetails(*SelectedGame(), top);
    }
}

void SavesScreen::DrawGameDetails(const SavedGame &game, int top)
{
    const int line = m_layout->dialog_line_height;
    int downloads = 0;
    for (size_t i = 0; i < game.items.size(); i++)
    {
        downloads += game.items[i].is_download ? 1 : 0;
    }
    const int saves = (int)game.items.size() - downloads;
    DrawDetailLine(m_ui, *m_layout, (saves == 1) ? Translated("1 save") : FormatText(Translated("%d saves"), saves), top, COLOR_LIGHT_GREY);
    DrawDetailLine(m_ui, *m_layout, DescribeBlocks(game.blocks), top + line, COLOR_LIGHT_GREY);
    DrawDetailLine(m_ui, *m_layout, Say("ID %1", game.title_id), top + 2 * line, COLOR_GREY);
    if (downloads > 0)
    {
        DrawDetailLine(
            m_ui, *m_layout, (downloads == 1) ? Translated("1 download") : FormatText(Translated("%d downloads"), downloads), top + 3 * line, COLOR_LIGHT_GREY);
    }
}

void SavesScreen::DrawItemDetails(const SavedItem &item, int top)
{
    const int line = m_layout->dialog_line_height;
    DrawDetailLine(m_ui, *m_layout, FormatFileTime(item.changed), top, COLOR_LIGHT_GREY);
    DrawDetailLine(m_ui, *m_layout, DescribeBlocks(item.blocks), top + line, COLOR_LIGHT_GREY);
    DrawDetailLine(m_ui, *m_layout, FileNameOf(item.folder), top + 2 * line, COLOR_GREY);
    if (!item.can_copy)
    {
        DrawDetailLine(m_ui, *m_layout, Translated("Can't be copied"), top + 3 * line, COLOR_WARNING);
    }
}
