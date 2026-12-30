#include "music_screen.h"
#include "array_length.h"
#include "list_panels.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "setting_labels.h"
#include "song_files.h"
#include "file_search.h"
#include "text_fit.h"
#include "text_utils.h"
#include "translation.h"

static const int SKIP_MS = 10 * 1000;
static const size_t COVER_FILE_MAX = 4 * 1024 * 1024;

MusicScreen::MusicScreen(const MusicParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_music(parts.music),
      m_settings_user(parts.settings_user), m_layout(&g_Layout480), m_pane(parts.drives), m_open(false)
{
    m_pane.ShowOnly(SONG_EXTENSIONS);
}

void MusicScreen::Configure(const Layout *layout)
{
    m_layout = layout;
}

void MusicScreen::Run(const std::string &path)
{
    m_open = true;
    OpenStart(path);
    m_input.WaitForRelease();
    while (m_open)
    {
        UpdateCover();
        m_pane.List().Prepare(ListPanelArea(m_ui, *m_layout));
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
        m_pane.FollowDrives();
    }
    m_cover.Clear();
    m_cover_folder.erase();
    m_input.WaitForRelease();
}

void MusicScreen::OpenStart(const std::string &path)
{
    if (!path.empty() && IsSong(path))
    {
        OpenFolderOf(path);
        PlaySelected();
    }
    else if (!path.empty())
    {
        TellProblem(m_pane.OpenFolder(path));
    }
    else if (m_music.HasSong())
    {
        OpenFolderOf(m_music.SongPath());
    }
    else
    {
        // Without one yet the drives
        m_pane.OpenFolder(FolderExists(m_settings.folder) ? m_settings.folder : "");
    }
}

void MusicScreen::OpenFolderOf(const std::string &path)
{
    m_pane.OpenFolder(ParentPath(path));
    m_pane.Select(FileNameOf(path));
}

void MusicScreen::TellProblem(const std::string &problem)
{
    if (!problem.empty())
    {
        m_dialogs.TellError(problem);
    }
}

// The pad

void MusicScreen::HandleButtons()
{
    const int buttons = m_input.DigitalButtons();
    const int other_buttons = buttons & (XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_START);
    if (m_input.AnalogButton() < 0 && other_buttons == 0)
    {
        m_pane.List().HandleDirections(buttons, ListPanelArea(m_ui, *m_layout));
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
    else
    {
        HandleAnalogButton(m_input.AnalogButton());
    }
}

void MusicScreen::HandleAnalogButton(int button)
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
        m_music.TogglePause();
        break;
    case XINPUT_GAMEPAD_WHITE:
        m_music.Skip(-SKIP_MS);
        break;
    case XINPUT_GAMEPAD_BLACK:
        m_music.Skip(SKIP_MS);
        break;
    case XINPUT_GAMEPAD_LEFT_TRIGGER:
        m_music.Previous();
        break;
    case XINPUT_GAMEPAD_RIGHT_TRIGGER:
        m_music.Next();
        break;
    default:
        break;
    }
}

void MusicScreen::OpenSelected()
{
    if (m_pane.Entries().empty())
    {
        return;
    }
    if (m_pane.Selected().is_folder)
    {
        TellProblem(m_pane.OpenSelected());
    }
    else
    {
        PlaySelected();
    }
}

void MusicScreen::GoUp()
{
    if (m_pane.ShowsDrives())
    {
        m_open = false;
        return;
    }
    TellProblem(m_pane.GoUp());
}

// With the folder's others, in the order they are shown
void MusicScreen::PlaySelected()
{
    std::vector<std::string> paths;
    int first = 0;
    for (size_t i = 0; i < m_pane.Entries().size(); i++)
    {
        const FileEntry &entry = m_pane.Entries()[i];
        if (!entry.is_folder)
        {
            first = ((int)i == m_pane.List().Selected()) ? (int)paths.size() : first;
            paths.push_back(JoinPath(m_pane.Folder(), entry.name));
        }
    }
    m_music.Play(SongsOf(paths), first);
}

void MusicScreen::PlayFolder()
{
    FileSearch search(m_pane.Folder(), IsSong);
    m_dialogs.RunProgress(search, "Looking for songs");
    if (search.IsCancelled())
    {
        return;
    }
    if (search.Paths().empty())
    {
        m_dialogs.Tell("Music player", "There are no songs in this folder or the ones in it.");
        return;
    }
    const int count = (int)search.Paths().size();
    m_music.Play(SongsOf(search.Paths()), m_settings.shuffle ? (int)(GetTickCount() % count) : 0);
}

static std::string describe_repeat(RepeatMode mode)
{
    static const char *const names[REPEAT_MODE_COUNT] = {"off", "all songs", "this song"};
    return Translated(names[mode]);
}

void MusicScreen::ShowMenu()
{
    enum
    {
        MENU_PLAY_FOLDER,
        MENU_STOP,
        MENU_SHUFFLE,
        MENU_REPEAT,
        MENU_USE_FOLDER,
        MENU_CLOSE
    };
    MusicSettings settings = m_settings;
    int item = MENU_PLAY_FOLDER;
    while (item >= 0)
    {
        const bool in_folder = !m_pane.ShowsDrives();
        SettingLabels labels;
        labels.Add("Play this folder and all in it", in_folder);
        labels.Add("Stop", m_music.HasSong());
        labels.AddSwitch("Shuffle", settings.shuffle);
        labels.Add(Say("Repeat: %1", describe_repeat(settings.repeat)));
        labels.Add("Use as the music folder", in_folder && !EqualsIgnoreCase(settings.folder, m_pane.Folder()));
        labels.Add("Close the music player");
        item = labels.Run(m_menus, L"Music player", (item == MENU_PLAY_FOLDER && !in_folder) ? MENU_SHUFFLE : item, MENU_FOOTER_TOP_LEVEL);
        switch (item)
        {
        case MENU_PLAY_FOLDER:
            PlayFolder();
            return;
        case MENU_STOP:
            m_music.Stop();
            return;
        case MENU_SHUFFLE:
            settings.shuffle = !settings.shuffle;
            ChangeSettings(settings);
            break;
        case MENU_REPEAT:
            settings.repeat = (RepeatMode)((settings.repeat + 1) % REPEAT_MODE_COUNT);
            ChangeSettings(settings);
            break;
        case MENU_USE_FOLDER:
            settings.folder = m_pane.Folder();
            ChangeSettings(settings);
            m_dialogs.Tell("Music folder", Say("The music player starts in %1, and audio CDs are copied there.", ShownPath(settings.folder)));
            return;
        case MENU_CLOSE:
            m_open = false;
            return;
        default:
            break;
        }
    }
}

void MusicScreen::ChangeSettings(const MusicSettings &settings)
{
    m_settings = settings;
    m_settings_user.ChangeMusicSettings(settings);
}

// Drawing

void MusicScreen::UpdateCover()
{
    static const char *const names[] = {"folder.jpg", "folder.png", "cover.jpg", "cover.png"};
    const std::string folder = m_music.HasSong() ? ParentPath(m_music.SongPath()) : "";
    if (folder == m_cover_folder)
    {
        return;
    }
    m_cover_folder = folder;
    m_cover.Clear();
    for (int i = 0; i < (int)ArrayLength(names) && !folder.empty() && m_cover.IsEmpty(); i++)
    {
        std::string data;
        if (ReadTextFile(JoinPath(folder, names[i]), COVER_FILE_MAX, data))
        {
            m_cover.LoadPicture(m_ui.Device(), std::vector<unsigned char>(data.begin(), data.end()));
        }
    }
}

void MusicScreen::Draw()
{
    DrawScreenFrame(m_ui, *m_layout, "Music player", L"A: play  X: pause  LT/RT: song  B: up  Start: menu  Back: exit");
    DrawSongs();
    DrawPlaying();
    const std::string failed = m_music.FailedPath();
    const std::string modes = Say("Shuffle %1   Repeat %2", m_settings.shuffle ? Translated("on") : Translated("off"), describe_repeat(m_settings.repeat));
    const std::string status = failed.empty() ? modes : Say("%1 can't be played.", FileNameOf(failed));
    DrawScreenStatus(m_ui, *m_layout, status, failed.empty() ? COLOR_WHITE : COLOR_YELLOW);
}

void MusicScreen::DrawSongs()
{
    const ListArea area = ListPanelArea(m_ui, *m_layout);
    const ListView &list = m_pane.List();
    DrawScreenPanel(m_ui, *m_layout, ListPanelBox(*m_layout), Widen(m_pane.Place()), COLOR_WHITE);
    if (m_pane.Entries().empty())
    {
        DrawListRow(m_ui, *m_layout, 0, Translated("(no songs)"), L"", COLOR_GREY);
        return;
    }
    list.DrawBar(m_ui, area, m_ui.GetTheme().selection);
    for (int i = list.FirstVisible(); i < list.EndVisible(area); i++)
    {
        const FileEntry &entry = m_pane.Entries()[i];
        const bool playing = m_music.HasSong() && !entry.is_folder && EqualsIgnoreCase(m_music.SongPath(), JoinPath(m_pane.Folder(), entry.name));
        const Color color = (i == list.Selected()) ? COLOR_YELLOW : (entry.is_folder || playing) ? COLOR_WHITE : COLOR_LIGHT_GREY;
        DrawListRow(m_ui, *m_layout, i - list.FirstVisible(), m_pane.RowName(i), playing ? L">" : L"", color);
    }
    list.DrawScrollBar(m_ui, area);
}

void MusicScreen::DrawPlaying()
{
    const std::wstring title = !m_music.HasSong() ? L"Nothing plays" : m_music.IsPlaying() ? L"Playing" : L"Paused";
    DrawScreenPanel(m_ui, *m_layout, DetailPanelBox(*m_layout), title, COLOR_WHITE);
    if (!m_music.HasSong())
    {
        return;
    }
    const SongTags tags = m_music.Tags();
    const std::string length = (m_music.Length() > 0) ? " / " + FormatDuration(m_music.Length()) : "";
    const std::string lines[] = {tags.title, tags.artist, tags.album, FormatDuration(m_music.Milliseconds()) + length};
    int top = DrawDetailPicture(m_ui, *m_layout, m_cover);
    for (int i = 0; i < (int)ArrayLength(lines); i++)
    {
        if (!lines[i].empty())
        {
            DrawDetailText(m_ui, *m_layout, lines[i], top, i == 0 ? COLOR_YELLOW : COLOR_LIGHT_GREY);
            top += m_layout->dialog_line_height;
        }
    }
    DrawProgress(top + m_layout->menu_item_gap);
}

void MusicScreen::DrawProgress(int top)
{
    if (m_music.Length() == 0)
    {
        return;
    }
    const PanelRect box = DetailPanelBox(*m_layout);
    const FLOAT left = (FLOAT)(box.left + m_layout->menu_selection_inset);
    const FLOAT right = (FLOAT)(box.right - m_layout->menu_selection_inset);
    const FLOAT bottom = (FLOAT)(top + m_layout->menu_selection_inset);
    const FLOAT part = (FLOAT)m_music.Milliseconds() / m_music.Length();
    const Theme &theme = m_ui.GetTheme();
    m_ui.Rect(left, (FLOAT)top, right, bottom, theme.button, theme.button);
    m_ui.Rect(left, (FLOAT)top, left + (right - left) * (part < 1.0f ? part : 1.0f), bottom, theme.map_standard, theme.map_standard);
}
