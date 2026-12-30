#include "audio_cd_screen.h"
#include "array_length.h"
#include "cd_copy_job.h"
#include "disc_drive.h"
#include "files.h"
#include "list_panels.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "smc.h"
#include "text_utils.h"
#include "translation.h"

static const DWORD DISC_INTERVAL_MS = 500;
static const int SKIP_MS = 10 * 1000;

AudioCdScreen::AudioCdScreen(const AudioCdParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_dialogs(parts.tools.dialogs), m_menus(parts.menus), m_keyboard(parts.keyboard),
      m_layout(&g_Layout480), m_playing(-1), m_open(false), m_disc_tick(0)
{
}

void AudioCdScreen::Configure(const Layout *layout)
{
    m_layout = layout;
}

void AudioCdScreen::Run()
{
    DiscDrive drive;
    m_tracks = drive.Open() ? drive.ReadTracks() : std::vector<CdTrack>();
    m_list.Reset((int)m_tracks.size(), 0);
    m_open = true;
    m_input.WaitForRelease();
    while (m_open)
    {
        WatchDisc();
        WatchPlayer();
        m_list.Prepare(ListPanelArea(m_ui, *m_layout));
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
    }
    Stop();
    m_input.WaitForRelease();
}

void AudioCdScreen::Play(int track)
{
    m_player.Play(m_tracks[track]);
    m_playing = track;
}

void AudioCdScreen::Stop()
{
    m_player.Stop();
    m_playing = -1;
}

void AudioCdScreen::WatchDisc()
{
    const DWORD now = GetTickCount();
    if (now - m_disc_tick < DISC_INTERVAL_MS)
    {
        return;
    }
    m_disc_tick = now;
    if (ReadTrayState() != TRAY_HAS_DISC)
    {
        Stop();
        m_open = false;
    }
}

void AudioCdScreen::WatchPlayer()
{
    if (!IsPlaying() || m_player.IsPlaying())
    {
        return;
    }
    const int next = m_playing + 1;
    m_playing = -1;
    if (m_player.HasFailed())
    {
        m_dialogs.TellError("The track can't be read.");
    }
    else
    {
        PlayIfThere(next);
    }
}

void AudioCdScreen::HandleButtons()
{
    const int analog = m_input.AnalogButton();
    const bool back = (m_input.DigitalButtons() & XINPUT_GAMEPAD_BACK) != 0;
    HandleMusicControl(m_input.TakeMusicControl());
    m_list.HandleDirections(m_input.DigitalButtons(), ListPanelArea(m_ui, *m_layout));
    if (analog < 0 && !back)
    {
        return;
    }
    m_input.WaitForRelease();
    if (back || analog == XINPUT_GAMEPAD_B)
    {
        m_open = false;
    }
    else if (analog == XINPUT_GAMEPAD_A && m_playing == m_list.Selected())
    {
        Stop();
    }
    else if (analog == XINPUT_GAMEPAD_A)
    {
        PlayIfThere(m_list.Selected());
    }
    else if (analog == XINPUT_GAMEPAD_WHITE || analog == XINPUT_GAMEPAD_BLACK)
    {
        m_player.Skip(analog == XINPUT_GAMEPAD_WHITE ? -SKIP_MS : SKIP_MS);
    }
    else if (analog == XINPUT_GAMEPAD_X && !m_tracks.empty())
    {
        AskWhatToCopy();
    }
}

void AudioCdScreen::HandleMusicControl(MusicControl control)
{
    switch (control)
    {
    case MUSIC_CONTROL_PAUSE:
        IsPlaying() ? Stop() : PlayIfThere(m_list.Selected());
        break;
    case MUSIC_CONTROL_STOP:
        Stop();
        break;
    case MUSIC_CONTROL_NEXT_SONG:
        PlayIfThere(m_playing + 1);
        break;
    case MUSIC_CONTROL_PREVIOUS_SONG:
        PlayIfThere(m_playing - 1);
        break;
    default:
        break;
    }
}

void AudioCdScreen::PlayIfThere(int track)
{
    if (track >= 0 && track < (int)m_tracks.size())
    {
        Play(track);
    }
}

void AudioCdScreen::AskWhatToCopy()
{
    const CdTrack selected = m_tracks[m_list.Selected()];
    const std::wstring track_label = Widen(FormatText(Translated("Track %d"), selected.number));
    const LPCWSTR labels[] = {L"All tracks", track_label.c_str()};
    static const bool enabled[] = {true, true};
    const MenuRequest menu = {L"Copy to FLAC files", labels, enabled, ArrayLength(labels), 0, MENU_FOOTER_TOP_LEVEL, NULL};
    const int choice = m_menus.Run(menu);
    if (choice >= 0)
    {
        Copy(choice == 0 ? m_tracks : std::vector<CdTrack>(1, selected));
    }
}

static bool has_copies(const std::vector<CdTrack> &tracks, const std::string &folder)
{
    for (size_t i = 0; i < tracks.size(); i++)
    {
        if (FileExists(JoinPath(folder, CdTrackFileName(tracks[i]))))
        {
            return true;
        }
    }
    return false;
}

bool AudioCdScreen::ConfirmCopying(const std::vector<CdTrack> &tracks, const std::string &folder) const
{
    const bool may_replace =
        !has_copies(tracks, folder) || m_dialogs.Ask("Copy to FLAC files", Say("%1 already has some of these tracks.", ShownPath(folder)), "Replace");
    return may_replace && ConfirmRoom(tracks);
}

// How large FLAC files get isn't known before, but hardly larger than on the CD
bool AudioCdScreen::ConfirmRoom(const std::vector<CdTrack> &tracks) const
{
    unsigned long long size = 0;
    for (size_t i = 0; i < tracks.size(); i++)
    {
        size += CdTrackBytes(tracks[i]);
    }
    const DriveRoom room = ReadDriveRoom(m_music_folder);
    return !room.is_free_known || size <= room.free ||
           m_dialogs.Ask("Copy to FLAC files", Say("This may not fit. It takes up to %1, and %2 is free.", FormatSize(size), FormatSize(room.free)), "Copy");
}

void AudioCdScreen::Copy(const std::vector<CdTrack> &tracks)
{
    const KeyboardRequest request = {"Artist - Album", "", FATX_NAME_MAX, false};
    std::string name;
    if (!m_keyboard.Run(request, name))
    {
        return;
    }
    const CdAlbum album(name);
    const std::string folder = JoinPath(m_music_folder, album.FolderName());
    if (!ConfirmCopying(tracks, folder))
    {
        return;
    }
    Stop();
    CdCopyJob job(tracks, album, folder);
    m_dialogs.RunProgress(job, Say("Copying to %1", ShownPath(folder)));
    const std::string copied = (job.CopiedCount() == 1) ? Say("1 track was copied to %1.", ShownPath(folder))
                                                        : Say("%1 tracks were copied to %2.", FormatText("%d", job.CopiedCount()), ShownPath(folder));
    if (!job.Error().empty())
    {
        m_dialogs.TellError(job.Error() + " " + copied);
    }
    else if (job.CopiedCount() > 0)
    {
        m_dialogs.Tell("Copy to FLAC files", copied);
    }
}

void AudioCdScreen::Draw()
{
    DrawScreenFrame(m_ui, *m_layout, "Audio CD", L"A: play or stop   X: copy to FLAC   B: back");
    DrawTracks();
    DrawDetails();
}

void AudioCdScreen::DrawTracks()
{
    const ListArea area = ListPanelArea(m_ui, *m_layout);
    DrawScreenPanel(m_ui, *m_layout, ListPanelBox(*m_layout), L"Tracks", COLOR_WHITE);
    if (m_tracks.empty())
    {
        DrawEmptyList(m_ui, *m_layout);
        return;
    }
    m_list.DrawBar(m_ui, area, m_ui.GetTheme().selection);
    for (int i = m_list.FirstVisible(); i < m_list.EndVisible(area); i++)
    {
        const std::string name = FormatText(Translated("Track %d"), m_tracks[i].number);
        DrawListRow(m_ui, *m_layout, i - m_list.FirstVisible(), name, i == m_playing ? L">" : L"", i == m_list.Selected() ? COLOR_YELLOW : COLOR_WHITE);
    }
    m_list.DrawScrollBar(m_ui, area);
}

void AudioCdScreen::DrawDetails()
{
    const int top = DetailPanelTop(*m_layout);
    const int line = m_layout->dialog_line_height;
    DrawScreenPanel(m_ui, *m_layout, DetailPanelBox(*m_layout), L"Track", COLOR_WHITE);
    if (!m_tracks.empty())
    {
        DrawDetailLine(m_ui, *m_layout, FormatDuration(CdTrackMilliseconds(m_tracks[m_list.Selected()])), top, COLOR_LIGHT_GREY);
    }
    if (IsPlaying())
    {
        DrawDetailLine(m_ui, *m_layout, FormatText(Translated("Playing track %d"), m_tracks[m_playing].number), top + line, COLOR_YELLOW);
        DrawDetailLine(m_ui, *m_layout, FormatDuration(m_player.Milliseconds()), top + 2 * line, COLOR_YELLOW);
    }
}
