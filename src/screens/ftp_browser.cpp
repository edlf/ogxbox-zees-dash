#include "ftp_browser.h"
#include "array_length.h"
#include "fatx_names.h"
#include "pane_view.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "setting_labels.h"
#include "text_utils.h"
#include "translation.h"

static const size_t NAME_MAX_LENGTH = 100;

struct OfferedCommand
{
    const char *label;
    const char *command;
};

FtpBrowser::FtpBrowser(const FileManagerParts &parts, FtpClient &client, FtpLogScreen &log)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_keyboard(parts.keyboard),
      m_screen(parts.screen), m_files(parts), m_client(client), m_log(log), m_layout(&g_Layout480), m_local(parts.drives),
      m_queue(parts.tools.dialogs, parts.menus), m_active(PANE_REMOTE), m_open(false)
{
}

EntryPane &FtpBrowser::Active()
{
    return IsRemote() ? (EntryPane &)m_remote : (EntryPane &)m_local;
}

void FtpBrowser::Run(const RemoteFolder &folder)
{
    const std::string &local_folder = m_client.Server().local_folder;
    m_open = true;
    m_active = PANE_REMOTE;
    m_remote.Show(folder, "");
    m_queue.Set(std::vector<QueuedTransfer>());
    if (local_folder.empty() || !FolderExists(local_folder) || !m_local.OpenFolder(local_folder).empty())
    {
        m_local.Refresh();
    }
    m_input.WaitForRelease();
    while (m_open)
    {
        const PaneView view(m_ui, *m_layout);
        m_local.FollowDrives();
        m_local.List().Prepare(view.Rows(view.HalfBox(PANE_LOCAL)));
        m_remote.List().Prepare(view.Rows(view.HalfBox(PANE_REMOTE)));
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
    }
    m_input.WaitForRelease();
}

void FtpBrowser::Draw()
{
    const PaneView view(m_ui, *m_layout);
    const EntryPane &active = Active();
    const int queued = (int)m_queue.Items().size();
    DrawScreenFrame(m_ui, *m_layout, Say("FTP: %1", m_client.Server().name), L"A: open  B: up  X: mark  Y: queue  Start: menu  Back: leave");
    view.DrawHalf(m_local, PANE_LOCAL, !IsRemote());
    view.DrawHalf(m_remote, PANE_REMOTE, IsRemote());
    DrawScreenStatus(m_ui, *m_layout, PaneView::DescribeEntries(active) + (queued > 0 ? FormatText(Translated("    Queue: %d"), queued) : ""));
}

bool FtpBrowser::RunTask(FtpTask &task, const std::string &title)
{
    m_dialogs.RunProgress(task, title);
    TellProblem(task.Error());
    return task.Error().empty() && !task.IsCancelled();
}

void FtpBrowser::TellProblem(const std::string &problem)
{
    if (!problem.empty())
    {
        m_dialogs.TellError(problem);
    }
}

void FtpBrowser::OpenRemote(const std::string &path, const std::string &selected)
{
    FtpReadFolder task(m_client, path);
    if (RunTask(task, "Reading the folder"))
    {
        m_remote.Show(task.Folder(), selected);
    }
}

void FtpBrowser::Reload()
{
    TellProblem(m_local.Refresh());
    OpenRemote(m_remote.Folder(), m_remote.Entries().empty() ? "" : m_remote.Selected().name);
}

// The pad

void FtpBrowser::HandleButtons()
{
    const PaneView view(m_ui, *m_layout);
    const int buttons = m_input.DigitalButtons();
    Active().List().HandleDirections(buttons, view.Rows(view.HalfBox(m_active)));

    const int analog = m_input.AnalogButton();
    const int other_buttons = buttons & (XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_START);
    if (analog < 0 && other_buttons == 0)
    {
        return;
    }
    m_input.WaitForRelease();
    if (other_buttons & XINPUT_GAMEPAD_BACK)
    {
        AskToLeave();
    }
    else if (other_buttons & XINPUT_GAMEPAD_START)
    {
        ShowMenu();
    }
    else
    {
        HandleAnalogButton(analog);
    }
}

void FtpBrowser::HandleAnalogButton(int button)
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
        AddToQueue();
        break;
    case XINPUT_GAMEPAD_BLACK:
        Active().InvertMarks();
        break;
    case XINPUT_GAMEPAD_WHITE:
        ShowMenu();
        break;
    case XINPUT_GAMEPAD_LEFT_TRIGGER:
        m_active = PANE_LOCAL;
        break;
    case XINPUT_GAMEPAD_RIGHT_TRIGGER:
        m_active = PANE_REMOTE;
        break;
    default:
        break;
    }
}

void FtpBrowser::OpenSelected()
{
    if (Active().Entries().empty())
    {
        return;
    }
    if (!Active().Selected().is_folder)
    {
        m_dialogs.Tell(Active().Selected().name, "Files don't open here. Y adds it to the queue.");
    }
    else if (IsRemote())
    {
        OpenRemote(m_remote.SelectedPath(), "");
    }
    else
    {
        TellProblem(m_local.OpenSelected());
    }
}

void FtpBrowser::GoUp()
{
    if (IsRemote())
    {
        const std::string folder = m_remote.Folder();
        if (folder != "/")
        {
            OpenRemote(ParentFtpPath(folder), FtpFileName(folder));
        }
    }
    else if (!m_local.ShowsDrives())
    {
        TellProblem(m_local.GoUp());
    }
}

void FtpBrowser::AskToLeave()
{
    m_open = !m_queue.Items().empty() && !m_dialogs.Ask("Disconnect", "What is in the queue wasn't transferred yet. Leave anyway?", "Leave");
}

// The menu

enum BrowserMenuItem : int
{
    BROWSER_TRANSFER,
    BROWSER_ADD,
    BROWSER_QUEUE,
    BROWSER_DELETE,
    BROWSER_RENAME,
    BROWSER_NEW_FOLDER,
    BROWSER_RELOAD,
    BROWSER_CONTROL,
    BROWSER_COMMAND,
    BROWSER_LOG,
    BROWSER_LEAVE
};

void FtpBrowser::ShowMenu()
{
    const bool has_entry = !Active().Entries().empty() && !Active().ShowsDrives();
    const bool is_writable = IsRemote() || m_local.IsWritable();
    const bool has_queue = !m_queue.Items().empty();
    const bool can_add = has_entry && (!IsRemote() || m_local.IsWritable());
    SettingLabels labels;
    labels.Add(has_queue ? Translated("Transfer the queue") : IsRemote() ? Translated("Download") : Translated("Upload"), has_queue || can_add);
    labels.Add("Add to the queue", can_add);
    labels.Add(FormatText(Translated("Queue: %d..."), (int)m_queue.Items().size()), has_queue);
    labels.Add("Delete...", has_entry && is_writable);
    labels.Add("Rename...", has_entry && is_writable);
    labels.Add("New folder...", is_writable);
    labels.Add("Read both again");
    labels.Add("Control the other Xbox...");
    labels.Add("Send a command...");
    labels.Add("Log...");
    labels.Add("Disconnect");
    const int choice = labels.Run(m_menus, L"FTP", BROWSER_TRANSFER, MENU_FOOTER_TOP_LEVEL);
    if (choice >= 0)
    {
        HandleMenuChoice((BrowserMenuItem)choice);
    }
}

void FtpBrowser::HandleMenuChoice(BrowserMenuItem choice)
{
    switch (choice)
    {
    case BROWSER_TRANSFER:
        if (!m_queue.Items().empty() || AddToQueue())
        {
            Transfer();
        }
        break;
    case BROWSER_ADD:
        AddToQueue();
        break;
    case BROWSER_QUEUE:
        ShowQueue();
        break;
    case BROWSER_DELETE:
        Delete();
        break;
    case BROWSER_RENAME:
        Rename();
        break;
    case BROWSER_NEW_FOLDER:
        CreateFolder();
        break;
    case BROWSER_RELOAD:
        Reload();
        break;
    case BROWSER_CONTROL:
        ControlXbox();
        break;
    case BROWSER_COMMAND:
        AskCommand();
        break;
    case BROWSER_LOG:
        ShowLog();
        break;
    default:
        AskToLeave();
        break;
    }
}

// Transfers

bool FtpBrowser::ConfirmReplacing(const std::vector<std::string> &names) const
{
    const std::vector<FileEntry> &there = IsRemote() ? m_local.Entries() : m_remote.Entries();
    int existing = 0;
    for (size_t i = 0; i < names.size(); i++)
    {
        for (size_t j = 0; j < there.size(); j++)
        {
            existing += EqualsIgnoreCase(there[j].name, names[i]) ? 1 : 0;
        }
    }
    const std::string what =
        (names.size() == 1) ? Say("%1 already exists", names[0]) : FormatText(Translated("%d of %d items already exist"), existing, (int)names.size());
    return existing == 0 || m_dialogs.Ask("Replace", Say("%1 in the other pane. Files with the same names are replaced, folders are merged.", what), "Replace");
}

bool FtpBrowser::AddToQueue()
{
    const std::vector<FileEntry> chosen = Active().Chosen();
    if (m_local.ShowsDrives() || (IsRemote() && !m_local.IsWritable()))
    {
        m_dialogs.Tell("Queue", "Open the folder for the files in the left pane first.");
        return false;
    }
    std::vector<std::string> names;
    for (size_t i = 0; i < chosen.size(); i++)
    {
        names.push_back(chosen[i].name);
    }
    names = (IsRemote() && !IsUsbPath(m_local.Folder())) ? MakeFatxNames(names) : names;
    if (chosen.empty() || !ConfirmReplacing(names))
    {
        return false;
    }
    for (size_t i = 0; i < chosen.size(); i++)
    {
        const std::string here = JoinPath(m_local.Folder(), names[i]);
        const std::string there = JoinFtpPath(m_remote.Folder(), chosen[i].name);
        const bool is_link = IsRemote() && chosen[i].is_link;
        const QueuedTransfer transfer = {!IsRemote(), chosen[i].is_folder, IsRemote() ? there : here, IsRemote() ? here : there, chosen[i].size, is_link};
        m_queue.Add(transfer);
    }
    return true;
}

void FtpBrowser::Transfer()
{
    FtpTransfer transfer(m_client, m_queue.Items());
    const bool is_done = RunTask(transfer, "Transferring");
    m_queue.Set(transfer.Unfinished());
    if (!transfer.Damaged().empty())
    {
        FtpCleanUp cleanup(m_client, transfer.Damaged());
        RunTask(cleanup, "Cleaning up");
    }
    Reload();
    if (is_done)
    {
        m_dialogs.Tell("Transferred", transfer.Summary());
    }
}

void FtpBrowser::ShowQueue()
{
    if (m_queue.Run())
    {
        Transfer();
    }
}

void FtpBrowser::ShowLog()
{
    m_screen.Show(&m_log);
    m_log.Run();
    m_screen.Show(this);
}

// Files

void FtpBrowser::Delete()
{
    if (IsRemote())
    {
        DeleteRemote();
    }
    else
    {
        const bool is_finished = m_files.Delete(m_local);
        const std::vector<std::string> marks_kept = is_finished ? std::vector<std::string>() : m_local.MarkedNames();
        TellProblem(m_local.Refresh());
        m_local.Mark(marks_kept);
    }
}

void FtpBrowser::DeleteRemote()
{
    const RemoteFolder chosen = m_remote.ChosenEntries();
    const std::string what = (chosen.entries.size() == 1) ? chosen.entries[0].name : FormatText(Translated("%d items"), (int)chosen.entries.size());
    if (m_dialogs.Ask("Delete", Say("Delete %1 from the server? This can't be undone.", what), "Delete"))
    {
        FtpDelete task(m_client, chosen);
        RunTask(task, Say("Deleting %1", what));
        const std::vector<std::string> marks_kept = task.IsCancelled() ? m_remote.MarkedNames() : std::vector<std::string>();
        const std::string selected = m_remote.Selected().name; // Reading the folder replaces the entry
        OpenRemote(m_remote.Folder(), selected);
        m_remote.Mark(marks_kept);
    }
}

void FtpBrowser::ChangeRemote(const std::vector<std::string> &commands)
{
    FtpCommands task(m_client, commands);
    if (RunTask(task, "Asking the server"))
    {
        OpenRemote(m_remote.Folder(), "");
    }
}

void FtpBrowser::Rename()
{
    if (!IsRemote())
    {
        m_files.Rename(m_local);
        TellProblem(m_local.Refresh());
        return;
    }
    const std::string old_name = m_remote.Selected().name;
    const KeyboardRequest request = {"Rename", old_name, NAME_MAX_LENGTH, false};
    std::string name;
    if (m_keyboard.Run(request, name) && !Trim(name).empty() && name != old_name)
    {
        std::vector<std::string> commands;
        commands.push_back("RNFR " + m_remote.SelectedPath());
        commands.push_back("RNTO " + JoinFtpPath(m_remote.Folder(), name));
        ChangeRemote(commands);
    }
}

void FtpBrowser::CreateFolder()
{
    if (!IsRemote())
    {
        m_files.CreateFolder(m_local);
        TellProblem(m_local.Refresh());
        return;
    }
    const KeyboardRequest request = {"New folder", "", NAME_MAX_LENGTH, false};
    std::string name;
    if (m_keyboard.Run(request, name) && !Trim(name).empty())
    {
        ChangeRemote(std::vector<std::string>(1, "MKD " + JoinFtpPath(m_remote.Folder(), name)));
    }
}

// Commands

void FtpBrowser::SendCommand(const std::string &command)
{
    FtpCommands task(m_client, std::vector<std::string>(1, command));
    if (RunTask(task, "Asking the server"))
    {
        m_dialogs.Tell(command, m_client.Answer());
    }
}

void FtpBrowser::AskCommand()
{
    const KeyboardRequest request = {"FTP command", "", NAME_MAX_LENGTH, false};
    std::string command;
    if (m_keyboard.Run(request, command) && !Trim(command).empty())
    {
        SendCommand(Trim(command));
    }
}

// Zee's Dash and UnleashX know these
void FtpBrowser::ControlXbox()
{
    static const OfferedCommand commands[] = {{"Open its DVD tray", "SITE EJECT"},
                                              {"Close its DVD tray", "SITE TRAYCLOSE"},
                                              {"DVD drive status", "SITE DRIVESTAT"},
                                              {"Reboot it", "SITE REBOOT"},
                                              {"Power cycle it", "SITE POWERCYCLE"},
                                              {"Shut it down", "SITE SHUTDOWN"}};
    SettingLabels labels;
    for (size_t i = 0; i < ArrayLength(commands); i++)
    {
        labels.Add(commands[i].label);
    }
    const int choice = labels.Run(m_menus, L"The other Xbox", 0, MENU_FOOTER_SUBMENU);
    if (choice >= 0)
    {
        SendCommand(commands[choice].command);
    }
}
