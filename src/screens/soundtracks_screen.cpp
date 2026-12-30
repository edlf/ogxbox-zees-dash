#include "soundtracks_screen.h"
#include "array_length.h"
#include "file_jobs.h"
#include "files.h"
#include "list_panels.h"
#include "screen_frame.h"
#include "soundtrack_files.h"
#include "text_utils.h"
#include "translation.h"

static const int SKIP_MS = 10 * 1000;

SoundtracksScreen::SoundtracksScreen(const SoundtracksParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_keyboard(parts.keyboard), m_music(parts.music),
      m_copier(parts.tools.dialogs, parts.menus, parts.keyboard), m_layout(&g_Layout480), m_in_soundtrack(false), m_open(false), m_playing(false),
      m_playing_soundtrack(0), m_playing_song(0)
{
}

void SoundtracksScreen::Configure(const Layout *layout)
{
    m_layout = layout;
}

void SoundtracksScreen::Run()
{
    m_open = true;
    m_in_soundtrack = false;
    Load();
    m_input.WaitForRelease();
    while (m_open)
    {
        WatchPlayer();
        OpenList().Prepare(ListPanelArea(m_ui, *m_layout));
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
    }
    StopPlaying();
    m_input.WaitForRelease();
    m_db = SoundtrackDb();
    m_soundtracks.clear();
}

void SoundtracksScreen::Load()
{
    if (!LoadSoundtracks(m_db))
    {
        m_dialogs.TellError("The list of soundtracks can't be read, or is damaged.");
    }
    ShowChanges();
}

bool SoundtracksScreen::Save()
{
    if (!SaveSoundtracks(m_db))
    {
        m_dialogs.TellError(Say("The list of soundtracks can't be saved. %1", DescribeFileError(GetLastError())));
        Load();
        return false;
    }
    ShowChanges();
    return true;
}

void SoundtracksScreen::ShowChanges()
{
    m_soundtracks = m_db.List();
    m_soundtrack_list.Reset((int)m_soundtracks.size(), m_soundtrack_list.Selected());
    m_in_soundtrack = m_in_soundtrack && SelectedSoundtrack() != NULL && !SelectedSoundtrack()->songs.empty();
    m_song_list.Reset(m_in_soundtrack ? (int)SelectedSoundtrack()->songs.size() : 0, m_song_list.Selected());
    m_marked.assign(m_song_list.Count(), false);
}

const Soundtrack *SoundtracksScreen::SelectedSoundtrack() const
{
    return m_soundtracks.empty() ? NULL : &m_soundtracks[m_soundtrack_list.Selected()];
}

const SoundtrackSong *SoundtracksScreen::SelectedSong() const
{
    return m_in_soundtrack ? &SelectedSoundtrack()->songs[m_song_list.Selected()] : NULL;
}

// Playing

bool SoundtracksScreen::IsPlaying(const SoundtrackSong &song) const
{
    return m_playing && m_playing_song == song.id && m_playing_soundtrack == SelectedSoundtrack()->id;
}

void SoundtracksScreen::PlaySong(int song)
{
    const Soundtrack &soundtrack = *SelectedSoundtrack();
    m_playing = true;
    m_playing_soundtrack = soundtrack.id;
    m_playing_song = soundtrack.songs[song].id;
    m_player.Play(SoundtrackSongPath(soundtrack.id, m_playing_song));
}

void SoundtracksScreen::WatchPlayer()
{
    if (!m_playing || m_player.IsPlaying())
    {
        return;
    }
    m_playing = false;
    if (m_player.HasFailed())
    {
        m_dialogs.TellError("The song can't be played.");
        return;
    }
    PlayNeighbor(1);
}

void SoundtracksScreen::PlayNeighbor(int step)
{
    const Soundtrack *soundtrack = m_in_soundtrack ? SelectedSoundtrack() : NULL;
    if (soundtrack == NULL || soundtrack->id != m_playing_soundtrack)
    {
        return;
    }
    const int count = (int)soundtrack->songs.size();
    for (int i = 0; i < count; i++)
    {
        if (soundtrack->songs[i].id == m_playing_song)
        {
            if (i + step >= 0 && i + step < count)
            {
                PlaySong(i + step);
            }
            return;
        }
    }
}

void SoundtracksScreen::StopPlaying()
{
    m_player.Stop();
    m_playing = false;
}

void SoundtracksScreen::HandleMusicControl(MusicControl control)
{
    switch (control)
    {
    case MUSIC_CONTROL_PAUSE:
        if (m_playing)
        {
            StopPlaying();
        }
        else if (m_in_soundtrack)
        {
            PlaySong(m_song_list.Selected());
        }
        break;
    case MUSIC_CONTROL_STOP:
        StopPlaying();
        break;
    case MUSIC_CONTROL_NEXT_SONG:
        PlayNeighbor(1);
        break;
    case MUSIC_CONTROL_PREVIOUS_SONG:
        PlayNeighbor(-1);
        break;
    default:
        break;
    }
}

// The pad

void SoundtracksScreen::HandleButtons()
{
    const int buttons = m_input.DigitalButtons();
    const int analog = m_input.AnalogButton();
    const int other_buttons = buttons & (XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_START);
    HandleMusicControl(m_input.TakeMusicControl());
    OpenList().HandleDirections(buttons, ListPanelArea(m_ui, *m_layout));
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
    else if (analog == XINPUT_GAMEPAD_WHITE || analog == XINPUT_GAMEPAD_BLACK)
    {
        m_player.Skip(analog == XINPUT_GAMEPAD_WHITE ? -SKIP_MS : SKIP_MS);
    }
    else if (analog == XINPUT_GAMEPAD_X)
    {
        MarkSong();
    }
    else if (analog == XINPUT_GAMEPAD_LEFT_TRIGGER || analog == XINPUT_GAMEPAD_RIGHT_TRIGGER)
    {
        MoveSong(analog == XINPUT_GAMEPAD_LEFT_TRIGGER ? -1 : 1);
    }
}

void SoundtracksScreen::OpenSelected()
{
    const SoundtrackSong *song = SelectedSong();
    if (song != NULL && IsPlaying(*song))
    {
        StopPlaying();
    }
    else if (song != NULL)
    {
        PlaySong(m_song_list.Selected());
    }
    else if (SelectedSoundtrack() != NULL && !SelectedSoundtrack()->songs.empty())
    {
        m_in_soundtrack = true;
        m_song_list.Reset((int)SelectedSoundtrack()->songs.size(), 0);
        m_marked.assign(m_song_list.Count(), false);
    }
}

void SoundtracksScreen::GoBack()
{
    m_open = m_in_soundtrack;
    m_in_soundtrack = false;
    StopPlaying();
}

void SoundtracksScreen::ShowMenu()
{
    if (m_in_soundtrack)
    {
        ShowSongMenu();
    }
    else
    {
        ShowSoundtrackMenu();
    }
}

void SoundtracksScreen::ShowSoundtrackMenu()
{
    enum
    {
        MENU_OPEN,
        MENU_COPY,
        MENU_RENAME,
        MENU_DELETE,
        MENU_CLOSE
    };
    static const LPCWSTR labels[] = {L"Show the songs", L"Copy its songs to...", L"Rename...", L"Delete...", L"Close the soundtracks"};
    const Soundtrack *soundtrack = SelectedSoundtrack();
    const bool is_there = soundtrack != NULL;
    const bool has_songs = is_there && !soundtrack->songs.empty();
    const bool enabled[] = {has_songs, has_songs, is_there, is_there, true};
    const std::wstring title = Widen(is_there ? soundtrack->name : Translated("Soundtracks"));
    const int initial = enabled[MENU_OPEN] ? MENU_OPEN : is_there ? MENU_RENAME : MENU_CLOSE;
    const MenuRequest menu = {title.c_str(), labels, enabled, ArrayLength(labels), initial, MENU_FOOTER_TOP_LEVEL, NULL};
    switch (m_menus.Run(menu))
    {
    case MENU_OPEN:
        OpenSelected();
        break;
    case MENU_COPY:
        CopySongs(soundtrack->songs);
        break;
    case MENU_RENAME:
        Rename();
        break;
    case MENU_DELETE:
        DeleteSoundtrack();
        break;
    case MENU_CLOSE:
        m_open = false;
        break;
    default:
        break;
    }
}

void SoundtracksScreen::ShowSongMenu()
{
    enum
    {
        MENU_PLAY,
        MENU_COPY,
        MENU_RENAME,
        MENU_UP,
        MENU_DOWN,
        MENU_DELETE,
        MENU_CLOSE
    };
    const SoundtrackSong &song = *SelectedSong();
    const size_t copied = SongsToCopy().size();
    const std::wstring copy_label = Widen((copied == 1) ? Translated("Copy to...") : FormatText(Translated("Copy %d songs to..."), (int)copied));
    const LPCWSTR labels[] = {
        IsPlaying(song) ? L"Stop" : L"Play", copy_label.c_str(), L"Rename...", L"Move up", L"Move down", L"Delete...", L"Close the soundtracks"};
    const bool enabled[] = {true, true, true, m_song_list.Selected() > 0, m_song_list.Selected() + 1 < m_song_list.Count(), true, true};
    const std::wstring title = Widen(song.name);
    const MenuRequest menu = {title.c_str(), labels, enabled, ArrayLength(labels), MENU_PLAY, MENU_FOOTER_TOP_LEVEL, NULL};
    switch (m_menus.Run(menu))
    {
    case MENU_PLAY:
        OpenSelected();
        break;
    case MENU_COPY:
        CopySongs(SongsToCopy());
        break;
    case MENU_RENAME:
        Rename();
        break;
    case MENU_UP:
        MoveSong(-1);
        break;
    case MENU_DOWN:
        MoveSong(1);
        break;
    case MENU_DELETE:
        DeleteSong();
        break;
    case MENU_CLOSE:
        m_open = false;
        break;
    default:
        break;
    }
}

// Changes

void SoundtracksScreen::Rename()
{
    const SoundtrackSong *song = SelectedSong();
    const unsigned int id = SelectedSoundtrack()->id;
    const std::string old_name = (song != NULL) ? song->name : SelectedSoundtrack()->name;
    const KeyboardRequest request = {
        song != NULL ? Translated("Name of the song") : Translated("Name of the soundtrack"), old_name, SOUNDTRACK_NAME_MAX, false};
    std::string name;
    if (!m_keyboard.Run(request, name) || Trim(name).empty() || name == old_name)
    {
        return;
    }
    if ((song != NULL) ? m_db.RenameSong(id, m_song_list.Selected(), name) : m_db.RenameSoundtrack(id, name))
    {
        Save();
    }
}

void SoundtracksScreen::DeleteSoundtrack()
{
    const Soundtrack soundtrack = *SelectedSoundtrack();
    const std::string songs = (soundtrack.songs.size() == 1) ? Translated("its song") : FormatText(Translated("its %d songs"), (int)soundtrack.songs.size());
    const std::string what = soundtrack.songs.empty() ? "" : Say(" and %1", songs);
    if (!m_dialogs.Ask("Delete", Say("Delete %1%2? This can't be undone.", soundtrack.name, what), "Delete"))
    {
        return;
    }
    // The list first: without its songs it would be wrong
    if (!m_db.RemoveSoundtrack(soundtrack.id) || !Save())
    {
        return;
    }
    const std::string folder = SoundtrackFolder(soundtrack.id);
    if (FolderExists(folder))
    {
        m_music.StopIn(folder);
        FileJob job(FileJob::REMOVE, std::vector<std::string>(1, folder), "");
        job.ForbidCancel();
        m_dialogs.RunProgress(job, "Deleting");
        if (!job.Error().empty())
        {
            m_dialogs.TellError(job.Error());
        }
    }
}

void SoundtracksScreen::DeleteSong()
{
    const unsigned int id = SelectedSoundtrack()->id;
    const SoundtrackSong song = *SelectedSong();
    if (!m_dialogs.Ask("Delete", Say("Delete %1? This can't be undone.", song.name), "Delete"))
    {
        return;
    }
    if (IsPlaying(song))
    {
        m_player.Stop();
        m_playing = false;
    }
    const std::string path = SoundtrackSongPath(id, song.id);
    m_music.StopIn(path);
    if (m_db.RemoveSong(id, m_song_list.Selected()) && Save() && FileExists(path) && !RemoveFile(path))
    {
        m_dialogs.TellError(DescribeFileError(GetLastError()));
    }
}

void SoundtracksScreen::MoveSong(int step)
{
    const int other = m_song_list.Selected() + step;
    if (m_in_soundtrack && m_db.SwapSongs(SelectedSoundtrack()->id, m_song_list.Selected(), other) && Save())
    {
        m_song_list.MoveBy(step);
    }
}

void SoundtracksScreen::MarkSong()
{
    if (m_in_soundtrack)
    {
        m_marked[m_song_list.Selected()] = !m_marked[m_song_list.Selected()];
        m_song_list.MoveBy(m_song_list.Selected() + 1 < m_song_list.Count() ? 1 : 0);
    }
}

std::vector<SoundtrackSong> SoundtracksScreen::SongsToCopy() const
{
    std::vector<SoundtrackSong> songs;
    for (size_t i = 0; i < m_marked.size(); i++)
    {
        if (m_marked[i])
        {
            songs.push_back(SelectedSoundtrack()->songs[i]);
        }
    }
    if (songs.empty())
    {
        songs.push_back(*SelectedSong());
    }
    return songs;
}

void SoundtracksScreen::CopySongs(const std::vector<SoundtrackSong> &songs)
{
    const Soundtrack source = *SelectedSoundtrack();
    if (m_copier.Run(m_db, source, songs))
    {
        ShowChanges();
    }
}

// Drawing

void SoundtracksScreen::Draw()
{
    DrawScreenFrame(m_ui,
                    *m_layout,
                    "Soundtracks",
                    m_in_soundtrack ? L"A: play  X: mark  B: back  LT/RT: move  Start: menu  Back: exit" : L"A: open   B: back   Start: menu   Back: exit");
    DrawList();
    DrawDetails();
    const std::string status = (m_soundtracks.size() == 1) ? Translated("1 soundtrack") : FormatText(Translated("%d soundtracks"), (int)m_soundtracks.size());
    DrawScreenStatus(m_ui, *m_layout, status);
}

void SoundtracksScreen::DrawList()
{
    const ListArea area = ListPanelArea(m_ui, *m_layout);
    const ListView &list = OpenList();
    const std::string title = m_in_soundtrack ? SelectedSoundtrack()->name : Translated("Hard disk");
    DrawScreenPanel(m_ui, *m_layout, ListPanelBox(*m_layout), Widen(title), COLOR_WHITE);
    if (m_soundtracks.empty())
    {
        DrawEmptyList(m_ui, *m_layout);
        return;
    }
    list.DrawBar(m_ui, area, m_ui.GetTheme().selection);
    for (int i = list.FirstVisible(); i < list.EndVisible(area); i++)
    {
        const bool playing = m_in_soundtrack && IsPlaying(SelectedSoundtrack()->songs[i]);
        const std::string &name = m_in_soundtrack ? SelectedSoundtrack()->songs[i].name : m_soundtracks[i].name;
        const bool marked = m_in_soundtrack && m_marked[i];
        const Color color = (i == list.Selected()) ? COLOR_YELLOW : marked ? COLOR_GREEN : COLOR_WHITE;
        const wchar_t *mark = (playing || (!m_in_soundtrack && !m_soundtracks[i].songs.empty())) ? L">" : L"";
        DrawListRow(m_ui, *m_layout, i - list.FirstVisible(), (marked ? "* " : "") + name, mark, color);
    }
    list.DrawScrollBar(m_ui, area);
}

void SoundtracksScreen::DrawDetails()
{
    const Soundtrack *soundtrack = SelectedSoundtrack();
    const SoundtrackSong *song = SelectedSong();
    const int top = DetailPanelTop(*m_layout);
    const int line = m_layout->dialog_line_height;
    DrawScreenPanel(m_ui, *m_layout, DetailPanelBox(*m_layout), song != NULL ? L"Song" : L"Soundtrack", COLOR_WHITE);
    if (song != NULL)
    {
        const std::string number = FormatText(Translated("Song %d of %d"), m_song_list.Selected() + 1, m_song_list.Count());
        DrawDetailLine(m_ui, *m_layout, number, top, COLOR_LIGHT_GREY);
        DrawDetailLine(m_ui, *m_layout, FormatDuration(song->milliseconds), top + line, COLOR_LIGHT_GREY);
        if (IsPlaying(*song))
        {
            DrawDetailLine(m_ui, *m_layout, Say("Playing %1", FormatDuration(m_player.Milliseconds())), top + 2 * line, COLOR_YELLOW);
        }
    }
    else if (soundtrack != NULL)
    {
        const std::string songs = (soundtrack->songs.size() == 1) ? Translated("1 song") : FormatText(Translated("%d songs"), (int)soundtrack->songs.size());
        DrawDetailLine(m_ui, *m_layout, songs, top, COLOR_LIGHT_GREY);
        DrawDetailLine(m_ui, *m_layout, FormatDuration(soundtrack->milliseconds), top + line, COLOR_LIGHT_GREY);
    }
}
