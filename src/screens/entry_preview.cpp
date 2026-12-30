#include "entry_preview.h"
#include "array_length.h"
#include "drives.h"
#include "files.h"
#include "menu_action.h"
#include "path_utils.h"
#include "text_utils.h"
#include "video_frame.h"

static const DWORD PREVIEW_DELAY_MS = 500; // Like UnleashX

EntryPreview::EntryPreview(Renderer &ui)
    : m_ui(ui), m_mode(PREVIEWS_OFF), m_silent(false), m_volume(100), m_selection_tick(0), m_tried(false), m_full_screen(false)
{
}

void EntryPreview::SetMode(PreviewMode mode)
{
    m_mode = mode;
    Stop();
}

void EntryPreview::Stop()
{
    m_video.Close();
    m_selection_tick = GetTickCount();
    m_tried = false;
    m_full_screen = false;
}

static bool is_playable(const std::string &path)
{
    return EndsWithIgnoreCase(path, ".xmv") && FileExists(path);
}

// Empty if there is none
static std::string find_video(const MenuEntry &entry)
{
    static const char *const names[] = {"attractmode.xmv", "preview.xmv"};
    const std::string chosen = NormalizePath(entry.preview);
    const std::string own = IsAbsolutePath(chosen) ? chosen : JoinPath(HOME_FOLDER, chosen);
    if (!entry.preview.empty() && is_playable(own))
    {
        return own;
    }
    const bool is_xbe = !entry.is_list && ParseMenuAction(entry.action) == ACTION_LAUNCH_XBE;
    for (int i = 0; i < (int)ArrayLength(names) && is_xbe; i++)
    {
        const std::string path = JoinPath(ParentPath(NormalizePath(entry.action)), names[i]);
        if (is_playable(path))
        {
            return path;
        }
    }
    return "";
}

void EntryPreview::Update(const MenuEntry &entry)
{
    if (!m_tried && m_mode != PREVIEWS_OFF && GetTickCount() - m_selection_tick >= PREVIEW_DELAY_MS)
    {
        const std::string path = find_video(entry);
        if (!path.empty())
        {
            const bool with_sound = m_mode == PREVIEWS_WITH_SOUND && !m_silent;
            const VideoRequest request = {path, with_sound ? m_volume : 0, true};
            m_video.Open(m_ui.Device(), request);
        }
        m_tried = true;
    }
    m_video.Advance();
}

void EntryPreview::Toggle()
{
    const bool was_shown = IsShown();
    Stop();
    m_tried = was_shown;
}

int EntryPreview::Draw(const PanelRect &box)
{
    return DrawVideoAtTop(m_ui, m_video, box);
}

void EntryPreview::DrawFullScreen(const Layout &layout)
{
    DrawVideoFullScreen(m_ui, m_video, layout);
}
