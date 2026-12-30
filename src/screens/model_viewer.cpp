#include "model_viewer.h"
#include "files.h"
#include "path_utils.h"
#include "screen_frame.h"
#include "text_fit.h"
#include "text_utils.h"
#include "translation.h"

static const FLOAT ZOOM_MAX = 4.0f;
static const FLOAT START_TURN = 0.6f;
static const FLOAT START_TILT = -0.35f;
static const FLOAT TURN_SPEED = 2.4f; // Radians each second
static const FLOAT IDLE_SPEED_SHARE = 0.25f;
static const FLOAT TILT_MAX = D3DX_PI / 2;
static const size_t MODEL_FILE_MAX = 8 * 1024 * 1024;

ModelViewer::ModelViewer(const ScreenTools &tools)
    : m_ui(tools.ui), m_input(tools.input), m_layout(&g_Layout480), m_index(0), m_triangle_count(0), m_turns(true), m_caption(true), m_open(false)
{
    const ModelView view = {START_TURN, START_TILT, 1.0f, 1.0f};
    m_view = view;
}

void ModelViewer::Configure(const Layout *layout)
{
    m_layout = layout;
}

bool ModelViewer::CanShow(const std::string &path)
{
    const std::string extension = ExtensionOf(path);
    return extension == "xbg" || extension == "xm";
}

size_t ModelViewer::Run(const std::vector<std::string> &paths, size_t index)
{
    m_paths = paths;
    m_index = index;
    m_caption = true;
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
    m_model.Clear();
    m_input.WaitForRelease();
    return m_index;
}

bool ModelViewer::LoadFile(const std::string &path)
{
    std::string data;
    if (!ReadTextFile(path, MODEL_FILE_MAX, data))
    {
        m_problem = Say("It can't be read, or it's larger than %1.", FormatSize(MODEL_FILE_MAX));
        return false;
    }
    const std::vector<unsigned char> file(data.begin(), data.end());
    std::string().swap(data);
    Model model;
    if (ExtensionOf(path) == "xbg" ? !ReadXbgModel(file, model) : !ReadXmModel(file, model))
    {
        m_problem = Translated("This kind of model can't be shown, or it's damaged.");
        return false;
    }
    m_triangle_count = 0;
    for (size_t i = 0; i < model.parts.size(); i++)
    {
        m_triangle_count += model.parts[i].is_lines ? 0 : model.parts[i].index_count / 3;
    }
    m_problem = Translated("There isn't enough memory for the model.");
    return m_model.Load(m_ui.Device(), model);
}

void ModelViewer::Load()
{
    m_model.Clear();
    m_view.turn = START_TURN;
    m_view.tilt = START_TILT;
    m_view.zoom = 1.0f;
    m_view.aspect = m_layout->width * PixelWidth(*m_layout) / m_layout->height;
    m_turns = true;
    if (LoadFile(m_paths[m_index]))
    {
        m_problem.erase();
    }
}

void ModelViewer::Turn(int digital_buttons)
{
    const FLOAT step = TURN_SPEED * m_clock.NextSeconds();
    static const int directions = XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT | XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN;
    m_turns = m_turns && (digital_buttons & directions) == 0;
    m_view.turn += (digital_buttons & XINPUT_GAMEPAD_DPAD_LEFT) ? step : (digital_buttons & XINPUT_GAMEPAD_DPAD_RIGHT) ? -step : 0.0f;
    m_view.turn += m_turns ? step * IDLE_SPEED_SHARE : 0.0f;
    m_view.tilt += (digital_buttons & XINPUT_GAMEPAD_DPAD_UP) ? step : (digital_buttons & XINPUT_GAMEPAD_DPAD_DOWN) ? -step : 0.0f;
    m_view.tilt = (m_view.tilt > TILT_MAX) ? TILT_MAX : (m_view.tilt < -TILT_MAX) ? -TILT_MAX : m_view.tilt;
}

void ModelViewer::HandleButtons()
{
    const int buttons = m_input.DigitalButtons();
    const int analog = m_input.AnalogButton();
    const int page = m_input.PageStep();
    Turn(buttons);
    if (analog < 0 && page == 0 && (buttons & XINPUT_GAMEPAD_BACK) == 0)
    {
        return;
    }
    m_input.WaitForRelease();
    if (page != 0 && m_paths.size() > 1)
    {
        const size_t step = (page < 0) ? m_paths.size() - 1 : 1;
        m_index = (m_index + step) % m_paths.size();
        Load();
    }
    m_view.zoom = (analog == XINPUT_GAMEPAD_A) ? (m_view.zoom >= ZOOM_MAX ? 1.0f : m_view.zoom * 2) : m_view.zoom;
    m_caption = (analog == XINPUT_GAMEPAD_X) ? !m_caption : m_caption;
    m_open = analog != XINPUT_GAMEPAD_B && (buttons & XINPUT_GAMEPAD_BACK) == 0;
}

void ModelViewer::Draw()
{
    m_ui.FillScreen(D3DCOLOR_XRGB(0, 0, 0));
    if (m_problem.empty())
    {
        m_ui.DrawModel(m_model, m_view);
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

void ModelViewer::DrawCaption()
{
    DrawCaptionBands(m_ui, *m_layout);
    const std::string triangles = (m_problem.empty() && m_triangle_count > 0) ? "   " + FormatText(Translated("%d triangles"), (int)m_triangle_count) : "";
    const std::wstring right_text = Widen(FormatText(Translated("%d of %d"), (int)m_index + 1, (int)m_paths.size()) + triangles);
    const int name_width = m_layout->margin_right - m_layout->margin_left - m_ui.TextWidth(FONT_TEXT, right_text.c_str()) - m_layout->menu_text_inset;
    m_ui.Text(
        FONT_TEXT, FitText(m_ui, FONT_TEXT, Widen(FileNameOf(m_paths[m_index])), name_width).c_str(), m_layout->margin_left, m_layout->title_y, COLOR_WHITE);
    m_ui.Text(FONT_TEXT, right_text.c_str(), m_layout->margin_right, m_layout->title_y, COLOR_LIGHT_GREY, XFONT_RIGHT);
    DrawScreenHint(m_ui, *m_layout, L"D-pad: turn  A: zoom  LT/RT: next  X: hide this  B: close");
}
