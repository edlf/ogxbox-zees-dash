#include "launcher.h"
#include "console_video.h"
#include "data_disc.h"
#include "files.h"
#include "modchip.h"
#include "frame_clock.h"
#include "path_utils.h"
#include "smc.h"
#include "xbe_file.h"
#include "translation.h"

static const FLOAT FADE_SECONDS = 0.28f;
static const int OPAQUE_ALPHA = 255;

Launcher::Launcher(const LauncherParts &parts)
    : m_ui(parts.ui), m_observer(parts.observer), m_screen(parts.screen), m_drives(parts.drives), m_network(parts.network), m_music(parts.music),
      m_light_for_programs(LED_AUTOMATIC)
{
}

void Launcher::DrawFaded(int alpha)
{
    m_ui.BeginFrame();
    m_screen.DrawBackdrop();
    m_ui.FillScreen(D3DCOLOR_ARGB(alpha, 0, 0, 0));
    m_ui.EndFrame();
}

void Launcher::FadeIn()
{
    FrameClock clock;
    for (FLOAT left = 1.0f; left > 0; left -= clock.NextSeconds() / FADE_SECONDS)
    {
        DrawFaded((int)(left * OPAQUE_ALPHA));
    }
}

void Launcher::Leave()
{
    // The observer would take more requests on the way out
    m_ui.SetFrameObserver(NULL);
    FrameClock clock;
    for (FLOAT faded = 0; faded < 1.0f; faded += clock.NextSeconds() / FADE_SECONDS)
    {
        DrawFaded((int)(faded * OPAQUE_ALPHA));
    }
    DrawFaded(OPAQUE_ALPHA);
    m_music.Stop();
    m_network.StopFtpForNow();
    SetLed(m_light_for_programs);
}

bool Launcher::CanStart(const std::string &path) const
{
    return !m_drives.DevicePath(ParentPath(path)).empty() && !IsOnDataDisc(path);
}

std::string Launcher::Launch(const std::string &path, const LaunchOptions &options)
{
    const std::string xbe = NormalizePath(path);
    XbeInfo info;
    if (!FileExists(xbe))
    {
        return Say("%1 doesn't exist.", ShownPath(xbe));
    }
    if (!CanStart(xbe))
    {
        return Translated("Programs only start from the hard disk or a game disc. Copy its folder to the hard disk first.");
    }
    if (!ReadXbeInfo(xbe, info))
    {
        return Say("%1 isn't an Xbox program.", ShownPath(xbe));
    }
    Leave();
    if (options.game_regions != 0)
    {
        SwitchVideoForGame(options.game_regions);
    }
    LaunchXbe(m_drives, xbe, options.argument);
    RestoreVideoAfterGame();
    m_ui.SetFrameObserver(&m_observer);
    return Say("%1 can't be started.", ShownPath(xbe));
}

std::string Launcher::Restart()
{
    return Launch(JoinPath(HOME_FOLDER, Drives::HomeProgram()));
}

void Launcher::Reboot()
{
    Leave();
    RebootConsole();
}

void Launcher::StartXeniumOs()
{
    Leave();
    ChooseXeniumOs();
    RebootConsole();
}

void Launcher::PowerCycle()
{
    Leave();
    PowerCycleConsole();
}

void Launcher::ShutDown()
{
    Leave();
    ShutDownConsole();
}

void Launcher::StartDefaultDashboard()
{
    Leave();
    LaunchDefaultDashboard();
}
