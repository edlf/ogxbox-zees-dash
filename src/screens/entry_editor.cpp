#include "entry_editor.h"
#include "menu_action.h"
#include "path_utils.h"
#include "setting_labels.h"
#include "text_utils.h"
#include "xbe_file.h"
#include "translation.h"
#include <algorithm>

static const size_t NAME_MAX_LENGTH = 40;

EntryEditor::EntryEditor(const EntryEditorParts &parts) : m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_keyboard(parts.keyboard), m_files(parts.files)
{
}

enum EntryField
{
    FIELD_NAME,
    FIELD_PICTURE,
    FIELD_PREVIEW,
    FIELD_PASSWORD,
    // An item's
    FIELD_ACTION,
    FIELD_FIRST_ARGUMENT,
    FIELD_SECOND_ARGUMENT,
    FIELD_TV_MODE,
    // A list's
    FIELD_FOLDERS = FIELD_ACTION,
    FIELD_SORTED,
    FIELD_BATCH
};

static std::string describe_file(const std::string &path)
{
    return path.empty() ? Translated("automatic") : FileNameOf(NormalizePath(path));
}

static std::string describe_action(const std::string &action)
{
    const std::vector<OfferedAction> offered = OfferedActions();
    for (size_t i = 0; i < offered.size(); i++)
    {
        if (EqualsIgnoreCase(offered[i].name, action))
        {
            return offered[i].label;
        }
    }
    return action.empty() ? Translated("nothing") : DescribeMenuAction(action);
}

static bool takes_second_argument(const MenuEntry &item)
{
    const MenuAction action = ParseMenuAction(item.action);
    return action != ACTION_NONE && action != ACTION_LAUNCH_XBE;
}

static std::string describe_tv_mode(VideoStandard standard)
{
    return (standard == STANDARD_UNKNOWN) ? Translated("as in the settings") : DescribeVideoStandard(standard);
}

static void add_fields(const MenuEntry &entry, SettingLabels &labels)
{
    labels.Add(Say("Name: %1", entry.text));
    labels.Add(Say("Picture: %1...", describe_file(entry.icon)));
    labels.Add(Say("Preview video: %1...", describe_file(entry.preview)));
    labels.AddSwitch("Password", !entry.password.empty());
    if (entry.is_list)
    {
        labels.Add(FormatText(Translated("Folders with games: %d..."), (int)entry.game_folders.size()));
        labels.AddSwitch("Sorted by name", entry.IsShownSorted(), !entry.batch);
        labels.AddSwitch("Runs everything in it (batch)", entry.batch);
        return;
    }
    labels.Add(Say("Opens: %1...", describe_action(entry.action)));
    labels.Add(Say("First argument: %1", entry.first_argument), ParseMenuAction(entry.action) != ACTION_NONE);
    labels.Add(Say("Second argument: %1", entry.second_argument), takes_second_argument(entry));
    labels.Add(Say("TV mode: %1", describe_tv_mode(entry.tv_standard)), ParseMenuAction(entry.action) == ACTION_LAUNCH_XBE);
}

void EntryEditor::Run(MenuEntry &entry)
{
    int field = FIELD_NAME;
    while (field >= 0)
    {
        SettingLabels labels;
        add_fields(entry, labels);
        field = labels.Run(m_menus, entry.is_list ? L"Change the list" : L"Change the entry", field, MENU_FOOTER_SUBMENU);
        if (field >= 0)
        {
            Change(field, entry);
        }
    }
}

void EntryEditor::Change(int field, MenuEntry &entry)
{
    switch (field)
    {
    case FIELD_NAME:
        AskName(entry.text);
        break;
    case FIELD_PICTURE:
        ChangePicture(entry);
        break;
    case FIELD_PREVIEW:
        ChangePreview(entry);
        break;
    case FIELD_PASSWORD:
        AskText("Password, empty for none", entry.password);
        break;
    default:
        entry.is_list ? ChangeList(field, entry) : ChangeItem(field, entry);
        break;
    }
}

void EntryEditor::ChangeItem(int field, MenuEntry &item)
{
    if (field == FIELD_ACTION)
    {
        AskAction(item);
    }
    else if (field == FIELD_TV_MODE)
    {
        item.tv_standard = (VideoStandard)((item.tv_standard + 1) % (STANDARD_PAL + 1));
    }
    else
    {
        AskText(field == FIELD_FIRST_ARGUMENT ? Translated("First argument") : Translated("Second argument"),
                field == FIELD_FIRST_ARGUMENT ? item.first_argument : item.second_argument);
    }
}

void EntryEditor::ChangeList(int field, MenuEntry &list)
{
    switch (field)
    {
    case FIELD_FOLDERS:
        ChangeFolders(list);
        break;
    case FIELD_SORTED:
        list.sorted = !list.sorted;
        break;
    default:
        list.batch = !list.batch;
        break;
    }
}

bool EntryEditor::AskText(const std::string &title, std::string &text)
{
    const KeyboardRequest request = {title, text, ENTRY_TEXT_MAX, false};
    std::string typed;
    if (!m_keyboard.Run(request, typed))
    {
        return false;
    }
    text = Trim(typed);
    return true;
}

bool EntryEditor::AskName(std::string &name)
{
    const KeyboardRequest request = {"Name", name, NAME_MAX_LENGTH, false};
    std::string typed;
    if (!m_keyboard.Run(request, typed))
    {
        return false;
    }
    if (Trim(typed).empty())
    {
        m_dialogs.TellError("The name can't be empty.");
        return false;
    }
    name = Trim(typed);
    return true;
}

// The program's title, or what the action is called
static std::string suggest_name(const std::string &action)
{
    XbeInfo info;
    const bool is_xbe = ParseMenuAction(action) == ACTION_LAUNCH_XBE && ReadXbeInfo(NormalizePath(action), info);
    const std::string title = is_xbe ? Trim(info.title) : "";
    return (title.empty() ? describe_action(action) : title).substr(0, NAME_MAX_LENGTH);
}

bool EntryEditor::AskItem(MenuEntry &item)
{
    if (!AskAction(item))
    {
        return false;
    }
    item.text = suggest_name(item.action);
    return AskName(item.text);
}

bool EntryEditor::AskAction(MenuEntry &item)
{
    enum
    {
        KIND_PROGRAM,
        KIND_ACTION,
        KIND_TYPED
    };
    SettingLabels labels;
    labels.Add("A program (.xbe)...");
    labels.Add("Something the dashboard does...");
    labels.Add("Type an action or a path...");
    const FileQuestion question = {"Which program?", " xbe ", NormalizePath(item.action)};
    std::string path;
    switch (labels.Run(m_menus, L"What does it open?", KIND_PROGRAM, MENU_FOOTER_SUBMENU))
    {
    case KIND_PROGRAM:
        if (!m_files.Run(question, path))
        {
            return false;
        }
        item.action = ConfigPath(path);
        return true;
    case KIND_ACTION:
        return ChooseAction(item.action);
    case KIND_TYPED:
        return AskText("Action or path of an .xbe", item.action);
    default:
        return false;
    }
}

bool EntryEditor::ChooseAction(std::string &action)
{
    const std::vector<OfferedAction> offered = OfferedActions();
    SettingLabels labels;
    int selected = 0;
    for (size_t i = 0; i < offered.size(); i++)
    {
        labels.Add(offered[i].label);
        selected = EqualsIgnoreCase(offered[i].name, action) ? (int)i : selected;
    }
    const int chosen = labels.Run(m_menus, L"What does it do?", selected, MENU_FOOTER_SUBMENU);
    if (chosen < 0)
    {
        return false;
    }
    action = offered[chosen].name;
    return true;
}

// Next to the program, if there is nothing yet
static std::string file_start(const MenuEntry &entry, const std::string &path)
{
    return NormalizePath((path.empty() && ParseMenuAction(entry.action) == ACTION_LAUNCH_XBE) ? entry.action : path);
}

void EntryEditor::ChangePicture(MenuEntry &entry)
{
    const FileQuestion question = {"Which picture?", " png jpg bmp dds xbx xpr ", file_start(entry, entry.icon)};
    AskFile(question, entry.icon);
}

void EntryEditor::ChangePreview(MenuEntry &entry)
{
    const FileQuestion question = {"Which video?", " xmv ", file_start(entry, entry.preview)};
    std::string path = entry.preview;
    if (!AskFile(question, path))
    {
        return;
    }
    if (IsUsbPath(NormalizePath(path)))
    {
        m_dialogs.TellError("Videos on USB drives can't be played. Copy it to the hard disk first.");
        return;
    }
    entry.preview = path;
}

bool EntryEditor::AskFile(const FileQuestion &question, std::string &path)
{
    enum
    {
        CHOICE_FILE,
        CHOICE_AUTOMATIC
    };
    SettingLabels labels;
    labels.Add("Choose a file...");
    labels.Add("Automatic", !path.empty());
    const int choice = path.empty() ? CHOICE_FILE : labels.Run(m_menus, Widen(question.title).c_str(), CHOICE_FILE, MENU_FOOTER_SUBMENU);
    std::string chosen;
    if (choice < 0 || (choice == CHOICE_FILE && !m_files.Run(question, chosen)))
    {
        return false;
    }
    path = chosen.empty() ? "" : ConfigPath(chosen);
    return true;
}

void EntryEditor::ChangeFolders(MenuEntry &list)
{
    std::vector<std::string> &folders = list.game_folders;
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        labels.Add("Add a folder...");
        for (size_t i = 0; i < folders.size(); i++)
        {
            labels.Add(ShownPath(folders[i]));
        }
        item = labels.Run(m_menus, L"Folders with games", item, MENU_FOOTER_SUBMENU);
        const FileQuestion question = {"Where are the games?", NULL, folders.empty() ? "" : folders.back()};
        std::string folder;
        if (item == 0 && m_files.Run(question, folder) && std::find(folders.begin(), folders.end(), folder) == folders.end())
        {
            folders.push_back(folder);
        }
        else if (item > 0 && m_dialogs.Ask("Folders with games", Say("Don't list the games in %1? They stay there.", ShownPath(folders[item - 1])), "Remove"))
        {
            folders.erase(folders.begin() + item - 1);
            item = 0;
        }
    }
}
