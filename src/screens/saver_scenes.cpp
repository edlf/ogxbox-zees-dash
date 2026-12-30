#include "saver_scenes.h"
#include "file_search.h"
#include "path_utils.h"
#include "picture_reader.h"
#include "text_fit.h"
#include "text_utils.h"
#include "video_frame.h"
#include "picture_fit.h"
#include <algorithm>

static const D3DCOLOR SAVER_SHADE = D3DCOLOR_ARGB(170, 0, 0, 0);
static const DWORD SAVER_STEP_MS = 30; // Per pixel
static const DWORD SLIDE_MS = 8000;
static const DWORD SLIDE_FADE_MS = 700;
static const int OPAQUE_ALPHA = 255;

TextScene::TextScene(Renderer &ui, const Layout &layout, const std::string &text)
    : m_ui(ui), m_layout(layout), m_text(FitText(ui, FONT_TITLE, Widen(text), layout.margin_right - layout.margin_left)), m_start_tick(GetTickCount())
{
}

// 0 to range and back, one per step
static int bounce(DWORD steps, int range)
{
    const int position = (int)(steps % (DWORD)(2 * range));
    return (position < range) ? position : 2 * range - position;
}

static std::wstring format_time()
{
    SYSTEMTIME now;
    GetLocalTime(&now);
    return Widen(FormatText("%02d:%02d", now.wHour, now.wMinute));
}

void TextScene::Draw()
{
    const std::wstring text = m_text.empty() ? format_time() : m_text;
    const DWORD steps = (GetTickCount() - m_start_tick) / SAVER_STEP_MS;
    const int x = bounce(steps, m_layout.width - m_ui.TextWidth(FONT_TITLE, text.c_str()));
    const int y = bounce(steps, m_layout.height - m_ui.FontHeight(FONT_TITLE));
    m_ui.DrawBackground();
    m_ui.FillScreen(SAVER_SHADE);
    m_ui.Text(FONT_TITLE, text.c_str(), x, y, COLOR_GREY);
}

VideoScene::VideoScene(Renderer &ui, const Layout &layout, const VideoRequest &request)
    : m_ui(ui), m_layout(layout), m_opened(m_video.Open(ui.Device(), request))
{
}

void VideoScene::Draw()
{
    m_video.Advance();
    m_ui.FillScreen(D3DCOLOR_XRGB(0, 0, 0));
    if (m_video.HasPicture())
    {
        DrawVideoFullScreen(m_ui, m_video, m_layout);
    }
}

static bool is_slide(const std::string &path)
{
    const std::string extension = ExtensionOf(path);
    return extension == "jpg" || extension == "jpeg" || extension == "png" || extension == "bmp";
}

SlideshowScene::SlideshowScene(Renderer &ui, const Layout &layout, const std::string &folder) : m_ui(ui), m_layout(layout), m_next(0), m_shown_tick(0)
{
    FileSearch search(folder, is_slide);
    search.Run();
    m_paths = search.Paths();
    srand(GetTickCount());
    std::random_shuffle(m_paths.begin(), m_paths.end());
    LoadNext();
}

bool SlideshowScene::Load(const std::string &path)
{
    std::vector<unsigned char> data;
    return ReadPictureFile(path, data).empty() && m_image.LoadPicture(m_ui.Device(), data);
}

// The old one goes first: there may not be room for two
void SlideshowScene::LoadNext()
{
    m_image.Clear();
    bool loaded = false;
    for (size_t tries = 0; tries < m_paths.size() && !loaded; tries++)
    {
        loaded = Load(m_paths[m_next]);
        m_next = (m_next + 1) % m_paths.size();
    }
    m_shown_tick = GetTickCount();
}

void SlideshowScene::Draw()
{
    if (GetTickCount() - m_shown_tick >= SLIDE_MS && m_paths.size() > 1)
    {
        LoadNext();
    }
    m_ui.FillScreen(D3DCOLOR_XRGB(0, 0, 0));
    if (IsUsable())
    {
        DrawPicture();
    }
}

void SlideshowScene::DrawPicture()
{
    const FitSize screen = {(FLOAT)m_layout.width, (FLOAT)m_layout.height};
    const FitSize size = PictureOnScreen(m_layout, m_image.Size());
    const FLOAT scale = ScaleToFit(size, screen);
    const FLOAT left = (screen.width - size.width * scale) / 2;
    const FLOAT top = (screen.height - size.height * scale) / 2;
    m_ui.DrawImage(m_image, left, top, screen.width - left, screen.height - top);

    const DWORD shown = GetTickCount() - m_shown_tick;
    // The only one stays
    const DWORD left_ms = (m_paths.size() == 1) ? SLIDE_FADE_MS : (shown < SLIDE_MS) ? SLIDE_MS - shown : 0;
    const DWORD from_edge = (shown < left_ms) ? shown : left_ms;
    if (from_edge < SLIDE_FADE_MS)
    {
        m_ui.FillScreen(D3DCOLOR_ARGB(OPAQUE_ALPHA - from_edge * OPAQUE_ALPHA / SLIDE_FADE_MS, 0, 0, 0));
    }
}
