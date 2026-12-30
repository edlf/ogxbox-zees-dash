#include "home_screen.h"
#include "array_length.h"
#include "files.h"
#include "list_panels.h"
#include "menu_action.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "text_fit.h"
#include "text_utils.h"
#include "version.h"
#include "xbe_file.h"
#include "translation.h"
#include <algorithm>

// Scrolling through the menu doesn't wait for the disk
static const DWORD DETAILS_DELAY_MS = 150;

static const wchar_t USUAL_HINT[] = L"A: select   B: back   X: recent   Y: info   Start: menu";
static const wchar_t HINT_WITHOUT_RECENT[] = L"A: select   B: back   Y: info   Start: menu";

HomeScreen::HomeScreen(Renderer &ui)
    : m_ui(ui), m_layout(&g_Layout480), m_usual_hint(USUAL_HINT), m_hint(USUAL_HINT), m_selection_tick(0), m_details_loaded(false), m_has_xbe(false),
      m_preview(ui)
{
}

void HomeScreen::Configure(const Layout *layout)
{
    m_layout = layout;
}

void HomeScreen::ShowMenu(const MenuEntry &menu)
{
    m_levels.clear();
    Open(menu, menu.entries);
}

void HomeScreen::Open(const MenuEntry &list, const std::vector<MenuEntry> &entries)
{
    m_levels.push_back(Level());
    Level &level = m_levels.back();
    level.list_entry = list;
    level.entries = entries;
    level.list.Reset((int)entries.size(), 0);
    ForgetDetails();
}

void HomeScreen::Refill(int index, const MenuEntry &list, const std::vector<MenuEntry> &entries)
{
    Level &level = m_levels[index];
    const int selected = level.list.Selected();
    level.list_entry = list;
    level.entries = entries;
    level.list.Reset((int)entries.size(), selected);
    ForgetDetails();
}

void HomeScreen::Select(const std::vector<int> &place)
{
    Level &level = m_levels.back();
    for (size_t i = 0; i < level.entries.size(); i++)
    {
        if (level.entries[i].in_config && level.entries[i].place == place)
        {
            level.list.Reset((int)level.entries.size(), (int)i);
        }
    }
}

int HomeScreen::MoveSelected(int step)
{
    Level &level = m_levels.back();
    const int from = level.list.Selected();
    const int to = from + step;
    if (step == 0 || to < 0 || to >= (int)level.entries.size() || !level.entries[to].in_config)
    {
        return 0;
    }
    std::swap(level.entries[from], level.entries[to]);
    level.list.MoveBy(step);
    return step;
}

void HomeScreen::SetHint(LPCWSTR hint)
{
    m_hint = (hint == NULL) ? m_usual_hint : hint;
}

void HomeScreen::SetHasRecent(bool has_recent)
{
    m_usual_hint = has_recent ? USUAL_HINT : HINT_WITHOUT_RECENT;
    m_hint = m_usual_hint;
}

void HomeScreen::ForgetDetails()
{
    m_selection_tick = GetTickCount();
    m_details_loaded = false;
    m_preview.Stop();
}

bool HomeScreen::Back()
{
    if (m_levels.size() < 2)
    {
        return false;
    }
    m_levels.pop_back();
    ForgetDetails();
    return true;
}

bool HomeScreen::HasSelection() const
{
    return !m_levels.empty() && !m_levels.back().entries.empty();
}

const MenuEntry &HomeScreen::Selected() const
{
    const Level &level = m_levels.back();
    return level.entries[level.list.Selected()];
}

void HomeScreen::HandleDirections(int digital_buttons)
{
    if (m_levels.back().list.HandleDirections(digital_buttons, ListPanelArea(m_ui, *m_layout)))
    {
        ForgetDetails();
    }
}

void HomeScreen::Update()
{
    m_levels.back().list.Prepare(ListPanelArea(m_ui, *m_layout));
    if (!m_details_loaded && GetTickCount() - m_selection_tick >= DETAILS_DELAY_MS)
    {
        LoadDetails();
        m_details_loaded = true;
    }
    if (HasSelection())
    {
        m_preview.Update(Selected());
    }
}

void HomeScreen::LoadDetails()
{
    m_has_xbe = false;
    m_picture.Clear();
    if (!HasSelection())
    {
        return;
    }
    const MenuEntry &entry = Selected();
    m_has_xbe = !entry.is_list && ParseMenuAction(entry.action) == ACTION_LAUNCH_XBE && ReadXbeInfo(NormalizePath(entry.action), m_xbe);
    LoadPicture(entry);
}

// The config's picture, one in the xbe's folder, the xbe's own, then the one
// its saved games have
bool HomeScreen::LoadPicture(const MenuEntry &entry)
{
    static const char *const names[] = {"icon.png", "icon.jpg", "avalaunch_icon.png", "mxm_thumb.jpg", "default.png", "default.jpg"};
    if (!entry.icon.empty())
    {
        const std::string icon = NormalizePath(entry.icon);
        if (m_picture.LoadFile(m_ui.Device(), IsAbsolutePath(icon) ? icon : JoinPath(HOME_FOLDER, icon)))
        {
            return true;
        }
    }
    if (!m_has_xbe)
    {
        return false;
    }
    const std::string xbe = NormalizePath(entry.action);
    for (int i = 0; i < (int)ArrayLength(names); i++)
    {
        const std::string path = JoinPath(ParentPath(xbe), names[i]);
        if (FileExists(path) && m_picture.LoadFile(m_ui.Device(), path))
        {
            return true;
        }
    }
    return m_picture.LoadPacked(ReadXbeTitleImage(xbe), 0) || m_picture.LoadFile(m_ui.Device(), FormatText("E:\\UDATA\\%08x\\TitleImage.xbx", m_xbe.title_id));
}

void HomeScreen::Draw()
{
    if (m_preview.IsFullScreen())
    {
        m_preview.DrawFullScreen(*m_layout);
        return;
    }
    DrawScreenFrame(m_ui, *m_layout, PROGRAM_NAME, m_hint);
    DrawMenu();
    DrawDetails();
    DrawScreenStatus(m_ui, *m_layout, m_status);
}

void HomeScreen::DrawMenu()
{
    const Level &level = m_levels.back();
    const ListArea area = ListPanelArea(m_ui, *m_layout);
    DrawScreenPanel(m_ui, *m_layout, ListPanelBox(*m_layout), Widen(m_levels.size() == 1 ? "Menu" : level.list_entry.text), COLOR_WHITE);
    if (level.entries.empty())
    {
        DrawEmptyList(m_ui, *m_layout);
        return;
    }

    level.list.DrawBar(m_ui, area, m_ui.GetTheme().selection);
    for (int i = level.list.FirstVisible(); i < level.list.EndVisible(area); i++)
    {
        const MenuEntry &entry = level.entries[i];
        const bool label = !entry.is_list && entry.action.empty();
        const Color color = (i == level.list.Selected()) ? COLOR_YELLOW : label ? COLOR_GREY : COLOR_WHITE;
        DrawListRow(m_ui, *m_layout, i - level.list.FirstVisible(), Translated(entry.text), (entry.is_list && !entry.batch) ? L">" : L"", color);
    }
    level.list.DrawScrollBar(m_ui, area);
}

void HomeScreen::DrawDetails()
{
    DrawScreenPanel(m_ui, *m_layout, DetailPanelBox(*m_layout), m_has_xbe ? L"Title" : L"Drives", COLOR_WHITE);
    if (!m_has_xbe && m_picture.IsEmpty() && !m_preview.IsShown())
    {
        DrawDrives(DetailPanelTop(*m_layout));
        return;
    }
    const int top = DrawPictureOrVideo();
    if (!m_has_xbe || !HasSelection())
    {
        return;
    }
    const int line = m_layout->dialog_line_height;
    DrawDetailLine(m_ui, *m_layout, FormatText("ID %08X", m_xbe.title_id), top, COLOR_LIGHT_GREY);
    DrawDetailLine(m_ui, *m_layout, DescribeXbeRegion(m_xbe.region), top + line, COLOR_LIGHT_GREY);
    DrawDetailLine(m_ui, *m_layout, ShownPath(ParentPath(NormalizePath(Selected().action))), top + 2 * line, COLOR_GREY);
}

int HomeScreen::DrawPictureOrVideo()
{
    if (!m_preview.IsShown())
    {
        return DrawDetailPicture(m_ui, *m_layout, m_picture);
    }
    const PanelRect panel = DetailPanelBox(*m_layout);
    const int inset = m_layout->menu_selection_inset;
    const int top = DetailPanelTop(*m_layout) + m_layout->menu_item_padding;
    const int text_height = 3 * m_layout->dialog_line_height + 2 * m_layout->dialog_padding;
    const PanelRect video = {panel.left + inset, top, panel.right - inset, panel.bottom - text_height};
    return m_preview.Draw(video) + m_layout->dialog_padding;
}

void HomeScreen::DrawDrives(int top)
{
    const Theme &theme = m_ui.GetTheme();
    const int left = m_layout->home_menu_right + m_layout->panel_gap + m_layout->menu_selection_inset;
    const int right = m_layout->margin_right - m_layout->menu_selection_inset;
    const int line = m_layout->dialog_line_height;
    const int bar_height = m_layout->menu_selection_inset;
    // Closer together if there are many
    const int room = DetailPanelBox(*m_layout).bottom - bar_height / 2 - top;
    const int pitch = min(line + 2 * bar_height, room / (int)max(m_drives.size(), 1u));
    for (size_t i = 0; i < m_drives.size(); i++)
    {
        const DriveSpace &drive = m_drives[i];
        DrawDetailLine(m_ui, *m_layout, Say("%1:  %2 free", DriveName(drive.letter), FormatSize(drive.free)), top, COLOR_LIGHT_GREY);
        const double used = 1.0 - (double)(LONGLONG)drive.free / (double)(LONGLONG)drive.total;
        const FLOAT bar_top = (FLOAT)(top + min(line, pitch - bar_height));
        const FLOAT bar_end = (FLOAT)left + (FLOAT)((right - left) * used);
        m_ui.Rect((FLOAT)left, bar_top, (FLOAT)right, bar_top + bar_height, theme.map_free, theme.map_free);
        m_ui.Rect((FLOAT)left, bar_top, bar_end, bar_top + bar_height, theme.map_standard, theme.map_extended);
        top += pitch;
    }
}
