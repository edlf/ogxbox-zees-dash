#include "file_manager_screen.h"
#include "archive_file.h"
#include "pane_view.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "setting_labels.h"
#include "song_files.h"
#include "text_utils.h"
#include "translation.h"

FileManagerScreen::FileManagerScreen(const FileManagerParts &parts, const FileViewers &viewers, DriveFormatter &formatter)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_screen(parts.screen), m_drives(parts.drives),
      m_actions(parts), m_formatter(formatter), m_editor(viewers.editor), m_music(viewers.music), m_videos(viewers.videos), m_servers(viewers.servers),
      m_pictures(parts.tools), m_models(parts.tools), m_layout(&g_Layout480), m_panes{FilePane(parts.drives), FilePane(parts.drives)}, m_active(0),
      m_is_wide(false), m_open(false)
{
}

void FileManagerScreen::Configure(const Layout *layout)
{
    m_layout = layout;
    m_pictures.Configure(layout);
    m_models.Configure(layout);
}

std::string FileManagerScreen::Run(const std::string &folder)
{
    m_open = true;
    m_launch.erase();
    TellProblem(folder.empty() ? m_panes[0].Refresh() : m_panes[0].OpenFolder(folder));
    TellProblem(m_panes[1].Refresh());
    m_input.WaitForRelease();
    while (m_open)
    {
        for (int i = 0; i < 2; i++)
        {
            m_panes[i].List().Prepare(PaneArea(i));
        }
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
        m_panes[0].FollowDrives();
        m_panes[1].FollowDrives();
    }
    m_input.WaitForRelease();
    return m_launch;
}

// Last, once the panes are drawn behind it as they are now
void FileManagerScreen::TellProblem(const std::string &problem)
{
    if (!problem.empty())
    {
        m_dialogs.TellError(problem);
    }
}

void FileManagerScreen::Reload()
{
    const std::string first = m_panes[0].Refresh();
    const std::string second = m_panes[1].Refresh();
    TellProblem(first);
    if (second != first)
    {
        TellProblem(second);
    }
}

void FileManagerScreen::HandleButtons()
{
    const int buttons = m_input.DigitalButtons();
    Active().List().HandleDirections(buttons, PaneArea(m_active));

    const int analog = m_input.AnalogButton();
    const int other_buttons = buttons & (XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_RIGHT_THUMB);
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
    else if (other_buttons & XINPUT_GAMEPAD_RIGHT_THUMB)
    {
        m_is_wide = !m_is_wide;
    }
    else
    {
        HandleAnalogButton(analog);
    }
}

void FileManagerScreen::HandleAnalogButton(int button)
{
    switch (button)
    {
    case XINPUT_GAMEPAD_A:
        OpenSelected();
        break;
    case XINPUT_GAMEPAD_B:
        GoUp();
        break;
    case XINPUT_GAMEPAD_X:
        Active().MarkSelected();
        break;
    case XINPUT_GAMEPAD_Y:
        AskOrder();
        break;
    case XINPUT_GAMEPAD_BLACK:
        Active().InvertMarks();
        break;
    case XINPUT_GAMEPAD_WHITE:
        ShowMenu();
        break;
    case XINPUT_GAMEPAD_LEFT_TRIGGER:
        m_active = 0;
        break;
    case XINPUT_GAMEPAD_RIGHT_TRIGGER:
        m_active = 1;
        break;
    default:
        break;
    }
}

void FileManagerScreen::OpenSelected()
{
    FilePane &pane = Active();
    if (pane.Entries().empty())
    {
        return;
    }
    const FileEntry selected = pane.Selected();
    if (pane.ShowsDrives() && !m_drives.IsMounted(selected.name[0]))
    {
        m_dialogs.Tell(DriveName(selected.name[0]) + ":", "It isn't formatted, or in a way the Xbox doesn't know. Start has a menu to format it.");
    }
    else if (selected.is_folder)
    {
        TellProblem(pane.OpenSelected());
    }
    else if (pane.IsInArchive())
    {
        m_dialogs.Tell(selected.name, "Copy it to the other pane to open it.");
    }
    else
    {
        OpenFile(pane.SelectedPath());
    }
}

void FileManagerScreen::OpenFile(const std::string &path)
{
    if (ExtensionOf(path) == "xbe")
    {
        m_launch = path;
        m_open = false;
    }
    else if (ArchiveFile::IsArchive(path))
    {
        OpenArchive(path);
    }
    else if (PictureViewer::CanShow(path))
    {
        ShowWithOthers(m_pictures, path);
    }
    else if (ModelViewer::CanShow(path))
    {
        ShowWithOthers(m_models, path);
    }
    else if (VideoPlayer::CanShow(path))
    {
        ShowWithOthers(m_videos, path);
    }
    else if (IsSong(path))
    {
        PlayMusic(path);
    }
    else if (TextEditor::IsText(path))
    {
        EditText(path);
    }
    else
    {
        m_dialogs.Tell(FileNameOf(path), "This kind of file can't be opened. Start has a menu to open it as text.");
    }
}

void FileManagerScreen::OpenArchive(const std::string &path)
{
    std::vector<ArchiveEntry> entries;
    if (m_actions.ReadArchive(path, entries))
    {
        Active().OpenArchive(path, entries);
    }
}

// In the pane's order. The last one shown is selected after.
template <typename Viewer> void FileManagerScreen::ShowWithOthers(Viewer &viewer, const std::string &path)
{
    const FilePane &pane = Active();
    std::vector<std::string> paths;
    std::vector<int> rows;
    size_t first = 0;
    for (size_t i = 0; i < pane.Entries().size(); i++)
    {
        const FileEntry &entry = pane.Entries()[i];
        if (!entry.is_folder && Viewer::CanShow(entry.name))
        {
            paths.push_back(JoinPath(pane.Folder(), entry.name));
            rows.push_back((int)i);
            first = (paths.back() == path) ? paths.size() - 1 : first;
        }
    }
    m_screen.Show(&viewer);
    const size_t last = viewer.Run(paths, first);
    m_screen.Show(this);
    Active().List().Reset((int)pane.Entries().size(), rows[last]);
}

void FileManagerScreen::PlayMusic(const std::string &path)
{
    m_screen.Show(&m_music);
    m_music.Run(path);
    m_screen.Show(this);
}

void FileManagerScreen::EditText(const std::string &path)
{
    if (!m_editor.Open(path))
    {
        return;
    }
    m_screen.Show(&m_editor);
    m_editor.Run();
    m_screen.Show(this);
    Reload();
}

void FileManagerScreen::GoUp()
{
    if (Active().ShowsDrives())
    {
        m_open = false;
        return;
    }
    TellProblem(Active().GoUp());
}

enum FileMenuItem : int
{
    FILE_MENU_COPY,
    FILE_MENU_COPY_MISSING,
    FILE_MENU_MOVE,
    FILE_MENU_UNPACK,
    FILE_MENU_ZIP,
    FILE_MENU_RENAME,
    FILE_MENU_DELETE,
    FILE_MENU_NEW_FOLDER,
    FILE_MENU_NEW_TEXT,
    FILE_MENU_OPEN_AS_TEXT,
    FILE_MENU_XBE_TITLE,
    FILE_MENU_SORT,
    FILE_MENU_INVERT,
    FILE_MENU_FORMAT,
    FILE_MENU_PROPERTIES,
    FILE_MENU_WIDTH,
    FILE_MENU_SERVERS,
    FILE_MENU_CLOSE
};

// Only what makes sense where it's opened
class FileMenu
{
  public:
    // Those that need something else first are shown, but can't be selected
    void Add(FileMenuItem item, const char *label, bool enabled = true)
    {
        m_items.push_back(item);
        m_labels.Add(label, enabled);
    }
    void AddFor(const FilePane &pane, bool has_target);
    void AddForDrive(bool can_format);
    // False if it was left
    bool Run(MenuRunner &menus, FileMenuItem &choice) const
    {
        const int selected = m_labels.Run(menus, L"File manager", 0, MENU_FOOTER_TOP_LEVEL);
        choice = (selected < 0) ? FILE_MENU_CLOSE : m_items[selected];
        return selected >= 0;
    }

  private:
    void AddForFile(const std::string &path, bool is_writable);

    std::vector<FileMenuItem> m_items;
    SettingLabels m_labels;
};

void FileMenu::AddFor(const FilePane &pane, bool has_target)
{
    const bool has_entry = !pane.Entries().empty();
    const bool is_writable = pane.IsWritable();
    const bool is_on_drive = !pane.IsInArchive();
    if (has_entry)
    {
        Add(FILE_MENU_COPY, "Copy to the other pane", has_target);
    }
    if (has_entry && is_on_drive)
    {
        Add(FILE_MENU_COPY_MISSING, "Copy only what's missing there", has_target);
        Add(FILE_MENU_MOVE, "Move to the other pane", has_target && is_writable);
        Add(FILE_MENU_ZIP, "Zip into the other pane...", has_target);
        if (ArchiveFile::IsArchive(pane.Selected().name) && !pane.Selected().is_folder)
        {
            Add(FILE_MENU_UNPACK, "Unpack into the other pane", has_target);
        }
        Add(FILE_MENU_RENAME, "Rename...", is_writable);
        Add(FILE_MENU_DELETE, "Delete...", is_writable);
    }
    if (is_on_drive)
    {
        Add(FILE_MENU_NEW_FOLDER, "New folder...", is_writable);
        Add(FILE_MENU_NEW_TEXT, "New text file...", is_writable);
    }
    if (has_entry && is_on_drive && !pane.Selected().is_folder)
    {
        AddForFile(pane.SelectedPath(), is_writable);
    }
    if (has_entry)
    {
        Add(FILE_MENU_SORT, "Sort by...");
        Add(FILE_MENU_INVERT, "Invert the marks");
        Add(FILE_MENU_PROPERTIES, "Properties");
    }
}

void FileMenu::AddForFile(const std::string &path, bool is_writable)
{
    if (ExtensionOf(path) == "xbe")
    {
        Add(FILE_MENU_XBE_TITLE, "Change the title...", is_writable);
    }
    else
    {
        Add(FILE_MENU_OPEN_AS_TEXT, "Open as text");
    }
}

void FileMenu::AddForDrive(bool can_format)
{
    Add(FILE_MENU_FORMAT, "Format...", can_format);
}

void FileManagerScreen::ShowMenu()
{
    const FilePane &pane = Active();
    FileMenu menu;
    FileMenuItem choice;
    if (!pane.ShowsDrives())
    {
        menu.AddFor(pane, Other().IsWritable());
    }
    else if (!pane.Entries().empty())
    {
        menu.AddForDrive(m_drives.CanFormat(pane.Selected().name[0]));
    }
    menu.Add(FILE_MENU_WIDTH, m_is_wide ? Translated("Two panes") : Translated("One wide pane"));
    menu.Add(FILE_MENU_SERVERS, "Other FTP servers...");
    menu.Add(FILE_MENU_CLOSE, "Close the file manager");
    if (menu.Run(m_menus, choice))
    {
        HandleMenuChoice(choice);
    }
}

void FileManagerScreen::HandleMenuChoice(FileMenuItem choice)
{
    FilePane &pane = Active();
    const std::string target = Other().Folder();
    bool is_finished = true;
    switch (choice)
    {
    case FILE_MENU_COPY:
        is_finished = m_actions.Copy(pane, target);
        break;
    case FILE_MENU_COPY_MISSING:
        is_finished = m_actions.CopyMissing(pane, target);
        break;
    case FILE_MENU_MOVE:
        is_finished = m_actions.Move(pane, target);
        break;
    case FILE_MENU_UNPACK:
        is_finished = m_actions.Unpack(pane, target);
        break;
    case FILE_MENU_ZIP:
        is_finished = m_actions.Zip(pane, target);
        break;
    case FILE_MENU_RENAME:
        m_actions.Rename(pane);
        break;
    case FILE_MENU_DELETE:
        is_finished = m_actions.Delete(pane);
        break;
    case FILE_MENU_NEW_FOLDER:
        m_actions.CreateFolder(pane);
        break;
    case FILE_MENU_NEW_TEXT:
        EditNewText();
        return;
    case FILE_MENU_OPEN_AS_TEXT:
        EditText(pane.SelectedPath());
        return;
    case FILE_MENU_XBE_TITLE:
        m_actions.ChangeXbeTitle(pane.SelectedPath());
        break;
    case FILE_MENU_SORT:
        AskOrder();
        return;
    case FILE_MENU_INVERT:
        pane.InvertMarks();
        return;
    case FILE_MENU_FORMAT:
        FormatSelectedDrive();
        return;
    case FILE_MENU_WIDTH:
        m_is_wide = !m_is_wide;
        return;
    case FILE_MENU_SERVERS:
        m_servers.Run();
        break;
    case FILE_MENU_PROPERTIES:
        m_actions.ShowProperties(pane);
        return;
    default:
        m_open = false;
        return;
    }
    const std::vector<std::string> marks_kept = is_finished ? std::vector<std::string>() : pane.MarkedNames();
    Reload();
    pane.Mark(marks_kept);
}

void FileManagerScreen::EditNewText()
{
    const std::string path = m_actions.CreateTextFile(Active());
    if (!path.empty())
    {
        EditText(path);
    }
}

// The pane's order is selected; choosing it again turns it around
void FileManagerScreen::AskOrder()
{
    static const char *const names[SORT_KEY_COUNT] = {"Name", "Size", "Type", "Date"};
    FilePane &pane = Active();
    if (pane.ShowsDrives())
    {
        return;
    }
    SettingLabels labels;
    for (int i = 0; i < SORT_KEY_COUNT; i++)
    {
        const bool is_current = pane.Order().key == i;
        labels.Add(std::string(Translated(names[i])) + (!is_current ? "" : pane.Order().is_reversed ? Translated("  (now, reversed)") : Translated("  (now)")));
    }
    const int choice = labels.Run(m_menus, L"Sort by", pane.Order().key, MENU_FOOTER_TOP_LEVEL);
    if (choice >= 0)
    {
        pane.SortBy((FileSortKey)choice);
    }
}

void FileManagerScreen::FormatSelectedDrive()
{
    const char letter = Active().Selected().name[0];
    // Nothing of it stays open, and its folders are gone after
    if (!Other().ShowsDrives() && Other().Folder()[0] == letter)
    {
        Other().OpenFolder("");
    }
    m_formatter.Run(letter);
    Reload();
}

ListArea FileManagerScreen::PaneArea(int pane) const
{
    const PaneView view(m_ui, *m_layout);
    return view.Rows(m_is_wide ? view.WholeBox() : view.HalfBox(pane));
}

void FileManagerScreen::Draw()
{
    const PaneView view(m_ui, *m_layout);
    DrawScreenFrame(m_ui, *m_layout, "File manager", L"A: open  B: up  X: mark  Y: sort  LT/RT: pane  Start: menu");
    if (m_is_wide)
    {
        view.DrawWhole(Active());
    }
    else
    {
        view.DrawHalf(m_panes[0], 0, m_active == 0);
        view.DrawHalf(m_panes[1], 1, m_active == 1);
    }
    DrawScreenStatus(m_ui, *m_layout, PaneView::DescribeEntries(Active()));
}
