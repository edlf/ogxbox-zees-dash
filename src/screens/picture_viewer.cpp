#include "picture_viewer.h"
#include "array_length.h"
#include "packed_textures.h"
#include "path_utils.h"
#include "picture_fit.h"
#include "picture_reader.h"
#include "screen_frame.h"
#include "text_fit.h"
#include "text_utils.h"
#include "translation.h"

static const int ZOOM_MAX = 4;
static const int PART_LAST = -1;
static const DWORD SLIDE_MS = 5000;
static const FLOAT PAN_SPEED = 0.7f; // Of the screen, each second

PictureViewer::PictureViewer(const ScreenTools &tools)
    : m_ui(tools.ui), m_input(tools.input), m_layout(&g_Layout480), m_index(0), m_part(0), m_part_count(1), m_zoom(1), m_center_x(0.5f), m_center_y(0.5f),
      m_caption(true), m_slideshow(false), m_shown_tick(0), m_open(false)
{
}

void PictureViewer::Configure(const Layout *layout)
{
    m_layout = layout;
}

bool PictureViewer::CanShow(const std::string &path)
{
    static const char *const types[] = {"jpg", "jpeg", "png", "bmp", "tga", "dds", "xbx", "xpr"};
    const std::string extension = ExtensionOf(path);
    for (int i = 0; i < (int)ArrayLength(types); i++)
    {
        if (extension == types[i])
        {
            return true;
        }
    }
    return false;
}

size_t PictureViewer::Run(const std::vector<std::string> &paths, size_t index)
{
    m_paths = paths;
    m_index = index;
    m_part = 0;
    m_caption = true;
    m_slideshow = false;
    m_open = true;
    m_input.WaitForRelease();
    Load();
    while (m_open)
    {
        m_ui.BeginFrame();
        Draw();
        m_ui.EndFrame();
        m_input.Read();
        HandleButtons();
    }
    m_image.Clear();
    m_input.WaitForRelease();
    return m_index;
}

bool PictureViewer::LoadFile(const std::string &path)
{
    std::vector<unsigned char> data;
    m_problem = ReadPictureFile(path, data);
    if (!m_problem.empty())
    {
        return false;
    }
    m_problem = Translated("This kind of picture can't be shown, or it's damaged.");
    const std::vector<PackedTexture> parts = ListPackedTextures(data);
    if (!parts.empty())
    {
        m_part_count = (int)parts.size();
        m_part = (m_part == PART_LAST) ? m_part_count - 1 : m_part;
        return m_image.LoadPacked(data, m_part);
    }
    return m_image.LoadPicture(m_ui.Device(), data);
}

// The old one goes first: there may not be room for two
void PictureViewer::Load()
{
    m_image.Clear();
    m_part_count = 1;
    m_problem = Translated("Loading...");
    m_zoom = 1;
    m_center_x = 0.5f;
    m_center_y = 0.5f;
    m_ui.BeginFrame();
    Draw();
    m_ui.EndFrame();
    if (LoadFile(m_paths[m_index]))
    {
        m_problem.erase();
    }
    m_part = (m_part == PART_LAST) ? 0 : m_part;
    m_shown_tick = GetTickCount();
}

bool PictureViewer::HasPart(int step) const
{
    return m_part + step >= 0 && m_part + step < m_part_count;
}

void PictureViewer::ShowNext(int step)
{
    if (HasPart(step))
    {
        m_part += step;
        Load();
    }
    else if (m_paths.size() > 1 || m_part_count > 1)
    {
        m_part = (step < 0) ? PART_LAST : 0;
        m_index = (m_index + m_paths.size() + step) % m_paths.size();
        Load();
    }
    // Loading can take longer than a press
    m_input.WaitForRelease();
    m_shown_tick = GetTickCount();
}

void PictureViewer::Pan(int digital_buttons)
{
    const FLOAT step = PAN_SPEED * m_clock.NextSeconds() / m_zoom;
    const FLOAT x = (digital_buttons & XINPUT_GAMEPAD_DPAD_LEFT) ? -step : (digital_buttons & XINPUT_GAMEPAD_DPAD_RIGHT) ? step : 0.0f;
    const FLOAT y = (digital_buttons & XINPUT_GAMEPAD_DPAD_UP) ? -step : (digital_buttons & XINPUT_GAMEPAD_DPAD_DOWN) ? step : 0.0f;
    m_center_x += x;
    m_center_y += y;
}

void PictureViewer::HandleButtons()
{
    const int buttons = m_input.DigitalButtons();
    const int analog = m_input.AnalogButton();
    const int page = m_input.PageStep();
    if (m_slideshow)
    {
        m_input.StayAwake();
    }
    if (m_zoom > 1)
    {
        Pan(buttons);
    }
    const int direction = (buttons & XINPUT_GAMEPAD_DPAD_LEFT) ? -1 : (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) ? 1 : 0;
    const int step = (m_zoom > 1) ? 0 : direction;
    if (step != 0 || (m_slideshow && GetTickCount() - m_shown_tick >= SLIDE_MS))
    {
        ShowNext(step != 0 ? step : 1);
        return;
    }
    if (analog < 0 && page == 0 && (buttons & (XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_BACK)) == 0)
    {
        return;
    }
    m_input.WaitForRelease();
    if (page != 0)
    {
        ShowNext(page);
        return;
    }
    if (buttons & XINPUT_GAMEPAD_START)
    {
        m_slideshow = !m_slideshow && (m_paths.size() > 1 || m_part_count > 1);
        m_caption = !m_slideshow;
        m_shown_tick = GetTickCount();
    }
    m_zoom = (analog == XINPUT_GAMEPAD_A) ? (m_zoom >= ZOOM_MAX ? 1 : m_zoom * 2) : m_zoom;
    m_caption = (analog == XINPUT_GAMEPAD_X) ? !m_caption : m_caption;
    m_open = analog != XINPUT_GAMEPAD_B && (buttons & XINPUT_GAMEPAD_BACK) == 0;
}

void PictureViewer::Draw()
{
    m_ui.FillScreen(D3DCOLOR_XRGB(0, 0, 0));
    if (m_problem.empty())
    {
        DrawPicture();
    }
    else
    {
        m_ui.Text(FONT_TEXT, Widen(m_problem).c_str(), m_layout->width / 2, m_layout->height / 2, COLOR_LIGHT_GREY, XFONT_CENTER);
    }
    if (m_caption)
    {
        DrawCaption();
    }
}

// A stretch of the picture and where it goes, on one axis
struct PictureSpan
{
    FLOAT screen_start;
    FLOAT screen_end;
    FLOAT start; // 0 to 1
    FLOAT end;
};

// size is the whole picture's on the screen. The center moves back when it
// would show more than there is.
static PictureSpan place_span(FLOAT size, FLOAT screen, FLOAT &center)
{
    if (size <= screen)
    {
        center = 0.5f;
        const PictureSpan whole = {(screen - size) / 2, (screen + size) / 2, 0.0f, 1.0f};
        return whole;
    }
    const FLOAT half = screen / size / 2;
    center = (center < half) ? half : (center > 1.0f - half) ? 1.0f - half : center;
    const PictureSpan part = {0.0f, screen, center - half, center + half};
    return part;
}

void PictureViewer::DrawPicture()
{
    const FitSize screen = {(FLOAT)m_layout->width, (FLOAT)m_layout->height};
    const FitSize size = PictureOnScreen(*m_layout, m_image.Size());
    const FLOAT scale = m_zoom * ScaleToFit(size, screen);
    const PictureSpan x = place_span(size.width * scale, screen.width, m_center_x);
    const PictureSpan y = place_span(size.height * scale, screen.height, m_center_y);
    const ImagePart part = {x.start, y.start, x.end, y.end};
    m_ui.DrawImage(m_image, x.screen_start, y.screen_start, x.screen_end, y.screen_end, part);
}

std::string PictureViewer::DescribePosition() const
{
    const std::string part = (m_part_count > 1) ? FormatText(Translated("picture %d of %d, file "), m_part + 1, m_part_count) : "";
    return part + FormatText(Translated("%d of %d"), (int)m_index + 1, (int)m_paths.size());
}

void PictureViewer::DrawCaption()
{
    DrawCaptionBands(m_ui, *m_layout);
    const std::string size = m_image.IsEmpty() ? "" : FormatText("   %u x %u", m_image.Size().width, m_image.Size().height);
    const std::wstring right_text = Widen(DescribePosition() + size);
    const int name_width = m_layout->margin_right - m_layout->margin_left - m_ui.TextWidth(FONT_TEXT, right_text.c_str()) - m_layout->menu_text_inset;
    m_ui.Text(
        FONT_TEXT, FitText(m_ui, FONT_TEXT, Widen(FileNameOf(m_paths[m_index])), name_width).c_str(), m_layout->margin_left, m_layout->title_y, COLOR_WHITE);
    m_ui.Text(FONT_TEXT, right_text.c_str(), m_layout->margin_right, m_layout->title_y, COLOR_LIGHT_GREY, XFONT_RIGHT);
    DrawScreenHint(m_ui, *m_layout, L"Left/Right: next  A: zoom  X: hide this  Start: slideshow  B: close");
}
