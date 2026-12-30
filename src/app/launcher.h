#ifndef LAUNCHER_H_
#define LAUNCHER_H_

#include "current_screen.h"
#include "drives.h"
#include "music_queue.h"
#include "network_services.h"
#include <string>

struct LauncherParts
{
    Renderer &ui;
    FrameObserver &observer; // The renderer's, off while leaving
    CurrentScreen &screen;
    Drives &drives;
    NetworkServices &network;
    MusicQueue &music;
};

// For one program
struct LaunchOptions
{
    LaunchOptions() : game_regions(0)
    {
    }
    unsigned int game_regions; // As in XbeInfo: the TV standard is one of theirs. 0: the console's
    std::string argument;      // For the program, empty for none
};

// Leaves the dashboard: every way out fades the screen, and ends the music and
// the connections first
class Launcher
{
  public:
    explicit Launcher(const LauncherParts &parts);

    void FadeIn();
    void SetLightForPrograms(LedColor color)
    {
        m_light_for_programs = color;
    }
    // From the hard disk or a disc: the Xbox restarts to start it, and has
    // nothing else then
    bool CanStart(const std::string &path) const;
    // Returns only if it can't be started, with why
    std::string Launch(const std::string &path, const LaunchOptions &options = LaunchOptions());
    // The dashboard itself
    std::string Restart();
    void Reboot();
    // Into a Xenium modchip's own menu
    void StartXeniumOs();
    void PowerCycle();
    void ShutDown();
    void StartDefaultDashboard();

  private:
    void Leave();
    void DrawFaded(int alpha);

    Renderer &m_ui;
    FrameObserver &m_observer;
    CurrentScreen &m_screen;
    Drives &m_drives;
    NetworkServices &m_network;
    MusicQueue &m_music;
    LedColor m_light_for_programs;
};

#endif // LAUNCHER_H_
