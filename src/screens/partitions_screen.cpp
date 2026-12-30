#include "partitions_screen.h"
#include "fatx_format.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "text_fit.h"
#include "text_utils.h"
#include "translation.h"

static const int ROWS_SHOWN = 8;
static const int STANDARD_PARTITIONS = 5; // E, C, X, Y and Z
static const char ROW_FORMAT[] = "%-4s  %-12s  %-12s  %10s  %-6s";

PartitionsScreen::PartitionsScreen(const PartitionsParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_dialogs(parts.tools.dialogs), m_drives(parts.drives), m_formatter(parts.formatter),
      m_layout(&g_Layout480), m_disk(0), m_open(false)
{
}

void PartitionsScreen::Configure(const Layout *layout)
{
    m_layout = layout;
}

void PartitionsScreen::Run()
{
    m_disk = 0;
    m_list.Reset(0, 0);
    Read();
    m_open = true;
    m_input.WaitForRelease();
    while (m_open)
    {
        m_list.Prepare(RowsArea());
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
    }
    m_input.WaitForRelease();
}

void PartitionsScreen::Read()
{
    for (int i = 0; i < DISK_COUNT; i++)
    {
        m_disks[i] = ReadDiskLayout(i);
    }
    m_list.Reset((int)Disk().partitions.size(), m_list.Selected());
}

void PartitionsScreen::HandleButtons()
{
    const int analog = m_input.AnalogButton();
    const bool back = (m_input.DigitalButtons() & XINPUT_GAMEPAD_BACK) != 0;
    if (analog < 0 && !back)
    {
        m_list.HandleDirections(m_input.DigitalButtons(), RowsArea());
        return;
    }
    m_input.WaitForRelease();
    if (back || analog == XINPUT_GAMEPAD_B)
    {
        m_open = false;
    }
    else if (analog == XINPUT_GAMEPAD_A && !Disk().partitions.empty())
    {
        Format();
    }
    else if (analog == XINPUT_GAMEPAD_LEFT_TRIGGER || analog == XINPUT_GAMEPAD_RIGHT_TRIGGER)
    {
        SwitchDisk();
    }
}

void PartitionsScreen::SwitchDisk()
{
    if (HasSecondDisk())
    {
        m_disk = 1 - m_disk;
        m_list.Reset((int)Disk().partitions.size(), 0);
    }
}

void PartitionsScreen::Format()
{
    const char letter = Selected().letter;
    const std::string problem =
        (letter == 0) ? Translated("The dashboard has no letter for this partition, so it can't be formatted here.") : m_formatter.WhyNot(letter);
    if (!problem.empty())
    {
        m_dialogs.Tell("Format", problem);
        return;
    }
    m_formatter.Run(letter);
    Read();
}

ListArea PartitionsScreen::RowsArea() const
{
    ListArea area;
    area.scroll_width = m_layout->menu_selection_inset / 2;
    area.left = m_layout->margin_left + m_layout->menu_selection_inset;
    area.right = m_layout->margin_right - m_layout->menu_selection_inset;
    area.top = m_layout->panel_top + m_layout->menu_first_item_offset + m_layout->file_row_height;
    area.row_height = m_layout->file_row_height;
    area.bar_height = m_layout->file_row_height;
    const int below = 2 * m_layout->dialog_line_height + 2 * m_layout->menu_selection_inset; // The selected one's lines, the map has a row
    const int room = (m_layout->panel_bottom - area.top - below) / area.row_height - 1;
    area.visible = (room < ROWS_SHOWN) ? room : ROWS_SHOWN;
    return area;
}

void PartitionsScreen::Draw()
{
    const std::string title = HasSecondDisk() ? FormatText(Translated("Partitions of hard disk %d"), m_disk + 1) : Translated("Hard disk partitions");
    DrawScreenFrame(m_ui, *m_layout, title, HasSecondDisk() ? L"A: format   LT/RT: other disk   B: back" : L"A: format   B: back");
    DrawTable();
    DrawScreenStatus(m_ui, *m_layout, DescribeTable());
}

std::string PartitionsScreen::DescribeTable() const
{
    static const char *const states[] = {"none, the BIOS has its own layout", "version %d", "version %d, not used by the BIOS"};
    const std::string size = (Disk().sectors > 0) ? Say("Disk: %1    ", FormatSize(Disk().sectors * SECTOR_BYTES)) : "";
    return Say("%1Partition table: %2", size, FormatText(Translated(states[Disk().table]), Disk().table_version));
}

static std::string describe_row(const DiskPartition &partition)
{
    const std::string name = (partition.letter == 0) ? "" : DriveName(partition.letter);
    const std::string number = FormatText("%2d %s", partition.number, name.empty() ? "" : name.substr(name.size() - 1).c_str());
    const std::string clusters = (partition.cluster_bytes == 0) ? "-" : FormatText("%uKB", partition.cluster_bytes / 1024);
    return FormatText(ROW_FORMAT,
                      number.c_str(),
                      FormatText("%012I64X", partition.start).c_str(),
                      FormatText("%012I64X", partition.start + partition.sectors).c_str(),
                      FormatSize(partition.sectors * SECTOR_BYTES).c_str(),
                      clusters.c_str());
}

void PartitionsScreen::DrawTable()
{
    const PanelRect box = {m_layout->margin_left, m_layout->panel_top, m_layout->margin_right, m_layout->panel_bottom};
    const ListArea area = RowsArea();
    const int text_left = area.left + m_layout->menu_selection_inset;
    const int header_top = area.top - area.row_height;
    DrawScreenPanel(m_ui, *m_layout, box, L"Partitions in use", COLOR_WHITE);
    if (Disk().partitions.empty())
    {
        m_ui.Text(FONT_TEXT, Translated(L"The hard disk can't be read.").c_str(), text_left, area.top, COLOR_GREY);
        return;
    }
    const std::string header = FormatText(ROW_FORMAT, Translated("Part"), Translated("Begin"), Translated("End"), Translated("Size"), "FATX");
    m_ui.Text(FONT_TABLE, Widen(header).c_str(), text_left, m_ui.TextYCentered(FONT_TABLE, header_top, area.top), COLOR_GREY);

    m_list.DrawBar(m_ui, area, m_ui.GetTheme().selection);
    for (int i = m_list.FirstVisible(); i < m_list.EndVisible(area); i++)
    {
        const int top = ListView::RowTop(area, i - m_list.FirstVisible());
        const Color color = (i == m_list.Selected()) ? COLOR_YELLOW : COLOR_WHITE;
        m_ui.Text(FONT_TABLE, Widen(describe_row(Disk().partitions[i])).c_str(), text_left, m_ui.TextYCentered(FONT_TABLE, top, top + area.bar_height), color);
    }
    m_list.DrawScrollBar(m_ui, area);

    const int map_top = area.top + area.visible * area.row_height + m_layout->menu_selection_inset;
    const int map_bottom = map_top + area.row_height - m_layout->menu_item_gap;
    DrawMap(map_top, map_bottom);
    DrawSelected(map_bottom + m_layout->menu_selection_inset);
}

void PartitionsScreen::DrawMap(int top, int bottom)
{
    const Theme &theme = m_ui.GetTheme();
    const ListArea area = RowsArea();
    const std::vector<DiskPartition> &partitions = Disk().partitions;
    unsigned long long end = Disk().sectors;
    for (size_t i = 0; i < partitions.size(); i++)
    {
        const unsigned long long partition_end = partitions[i].start + partitions[i].sectors;
        end = (partition_end > end) ? partition_end : end;
    }
    const double scale = (area.right - area.left) / (double)(LONGLONG)end;
    m_ui.Rect((FLOAT)area.left, (FLOAT)top, (FLOAT)area.right, (FLOAT)bottom, theme.map_free, theme.map_free);
    for (size_t i = 0; i < partitions.size(); i++)
    {
        // A pixel stays free between two of them
        const FLOAT left = area.left + (FLOAT)((double)(LONGLONG)partitions[i].start * scale);
        const FLOAT width = (FLOAT)((double)(LONGLONG)partitions[i].sectors * scale) - 1.0f;
        const D3DCOLOR kind = (partitions[i].number <= STANDARD_PARTITIONS) ? theme.map_standard : theme.map_extended;
        const D3DCOLOR color = ((int)i == m_list.Selected()) ? theme.map_selected : kind;
        m_ui.Rect(left, (FLOAT)top, left + (width < 1.0f ? 1.0f : width), (FLOAT)bottom, color, color);
    }
}

void PartitionsScreen::DrawSelected(int top)
{
    const DiskPartition &partition = Selected();
    const FatxVolume volume = {partition.sectors * SECTOR_BYTES, false};
    const bool too_small = partition.cluster_bytes != 0 && partition.cluster_bytes < FatxClusterBytes(volume);
    const bool is_mounted = partition.letter != 0 && m_drives.IsMounted(partition.letter);

    const std::string letter = (partition.letter == 0) ? Translated("Partition without a letter") : DriveName(partition.letter) + ":";
    std::string space = Translated("Not formatted");
    if (too_small)
    {
        space = Translated("Its clusters are too small for its size: files on it get damaged. Format it.");
    }
    else if (is_mounted)
    {
        space = Say("%1 free", FormatSize(m_drives.Space(partition.letter).free));
    }
    else if (partition.cluster_bytes != 0)
    {
        space = Translated("Not used by the dashboard");
    }
    const int left = RowsArea().left + m_layout->menu_selection_inset;
    m_ui.Text(FONT_TEXT, Widen(letter + "  " + partition.name).c_str(), left, top, COLOR_WHITE);
    m_ui.Text(FONT_TEXT, Widen(space).c_str(), left, top + m_layout->dialog_line_height, too_small ? COLOR_RED : COLOR_LIGHT_GREY);
}
