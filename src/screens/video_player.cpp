#include "video_player.h"
#include "data_disc.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "text_fit.h"
#include "text_utils.h"
#include "video_frame.h"
#include "translation.h"

const char VIDEO_EXTENSIONS[] = " xmv ";

static const DWORD CAPTION_MS = 4000;
static const int SKIP_MS = 10 * 1000;
static const char DAMAGED[] = "This video can't be played, or it's damaged.";

VideoPlayer::VideoPlayer(const VideoPlayerParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_music(parts.music), m_layout(&g_Layout480), m_index(0), m_volume(100), m_caption(false),
      m_shown_tick(0), m_open(false)
{
}

void VideoPlayer::Configure(const Layout *layout)
{
    m_layout = layout;
}

bool VideoPlayer::CanShow(const std::string &path)
{
    return ExtensionOf(path) == "xmv";
}

size_t VideoPlayer::Run(const std::vector<std::string> &paths, size_t index)
{
    const MusicPause quiet(m_music);
    m_paths = paths;
    m_index = index;
    m_caption = false;
    m_open = true;
    m_input.WaitForRelease();
    Load();
    while (m_open)
    {
        m_video.Advance();
        if (m_video.HasFailed())
        {
            m_problem = Translated(DAMAGED);
        }
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
        m_open = m_open && !m_video.HasEnded();
    }
    m_video.Close();
    m_input.WaitForRelease();
    return m_index;
}

std::string VideoPlayer::Open(const std::string &path)
{
    if (IsUsbPath(path) || IsOnDataDisc(path))
    {
        return Translated("Videos only play from the hard disk. Copy it there first.");
    }
    const VideoRequest request = {path, m_volume, false};
    return m_video.Open(m_ui.Device(), request) ? "" : Translated(DAMAGED);
}

void VideoPlayer::Load()
{
    m_video.Close();
    m_problem = Translated("Loading...");
    m_ui.BeginFrame();
    Draw();
    m_ui.EndFrame();
    m_problem = Open(m_paths[m_index]);
    m_shown_tick = GetTickCount();
}

void VideoPlayer::ShowNext(int step)
{
    if (m_paths.size() > 1)
    {
        m_index = (m_index + m_paths.size() + step) % m_paths.size();
        Load();
    }
}

void VideoPlayer::HandleButtons()
{
    const int buttons = m_input.DigitalButtons();
    const int analog = m_input.AnalogButton();
    if (m_problem.empty() && !m_video.IsPaused())
    {
        m_input.StayAwake();
    }
    HandleMusicControl(m_input.TakeMusicControl());
    if (!m_input.AnyPressed())
    {
        return;
    }
    m_input.WaitForRelease();
    if (analog == XINPUT_GAMEPAD_B || (buttons & XINPUT_GAMEPAD_BACK) != 0)
    {
        m_open = false;
    }
    else if (analog == XINPUT_GAMEPAD_A || (buttons & XINPUT_GAMEPAD_START) != 0)
    {
        TogglePause();
    }
    else if (analog == XINPUT_GAMEPAD_X)
    {
        m_caption = !ShowsCaption();
        m_shown_tick = GetTickCount() - CAPTION_MS;
    }
    else if (analog == XINPUT_GAMEPAD_WHITE || analog == XINPUT_GAMEPAD_BLACK)
    {
        m_video.Skip(analog == XINPUT_GAMEPAD_WHITE ? -SKIP_MS : SKIP_MS);
        m_shown_tick = GetTickCount();
    }
    else if (m_input.PageStep() < 0 || (buttons & XINPUT_GAMEPAD_DPAD_LEFT) != 0)
    {
        ShowNext(-1);
    }
    else if (m_input.PageStep() > 0 || (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) != 0)
    {
        ShowNext(1);
    }
}

void VideoPlayer::HandleMusicControl(MusicControl control)
{
    switch (control)
    {
    case MUSIC_CONTROL_PAUSE:
        TogglePause();
        break;
    case MUSIC_CONTROL_STOP:
        m_open = false;
        break;
    case MUSIC_CONTROL_NEXT_SONG:
        ShowNext(1);
        break;
    case MUSIC_CONTROL_PREVIOUS_SONG:
        ShowNext(-1);
        break;
    default:
        break;
    }
}

void VideoPlayer::TogglePause()
{
    m_video.TogglePause();
    m_shown_tick = GetTickCount();
}

bool VideoPlayer::ShowsCaption() const
{
    return m_caption || m_video.IsPaused() || !m_problem.empty() || GetTickCount() - m_shown_tick < CAPTION_MS;
}

void VideoPlayer::Draw()
{
    if (m_video.HasPicture())
    {
        DrawVideoFullScreen(m_ui, m_video, *m_layout);
    }
    else
    {
        m_ui.FillScreen(D3DCOLOR_XRGB(0, 0, 0));
    }
    if (!m_problem.empty())
    {
        m_ui.Text(FONT_TEXT, Widen(m_problem).c_str(), m_layout->width / 2, m_layout->height / 2, COLOR_LIGHT_GREY, XFONT_CENTER);
    }
    if (ShowsCaption())
    {
        DrawCaption();
    }
}

void VideoPlayer::DrawCaption()
{
    const std::string time = FormatDuration(m_video.Milliseconds()) + " / " + FormatDuration(m_video.Length());
    const std::wstring right_text = Widen(m_problem.empty() ? (m_video.IsPaused() ? Translated("Paused   ") : "") + time : "");
    const int name_width = m_layout->margin_right - m_layout->margin_left - m_ui.TextWidth(FONT_TEXT, right_text.c_str()) - m_layout->menu_text_inset;
    const std::wstring name = FitText(m_ui, FONT_TEXT, Widen(FileNameOf(m_paths[m_index])), name_width);
    DrawCaptionBands(m_ui, *m_layout);
    m_ui.Text(FONT_TEXT, name.c_str(), m_layout->margin_left, m_layout->title_y, COLOR_WHITE);
    m_ui.Text(FONT_TEXT, right_text.c_str(), m_layout->margin_right, m_layout->title_y, COLOR_LIGHT_GREY, XFONT_RIGHT);
    DrawScreenHint(m_ui, *m_layout, L"A: pause  White/Black: 10 s  LT/RT: other  X: hide this  B: close");
}
