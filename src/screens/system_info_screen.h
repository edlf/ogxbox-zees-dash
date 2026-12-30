#ifndef SYSTEM_INFO_SCREEN_H_
#define SYSTEM_INFO_SCREEN_H_

#include "dialog_presenter.h"
#include "info_pages.h"
#include "list_view.h"
#include "screen.h"

struct SystemInfoParts
{
    ScreenTools tools;
    const Drives &drives;
    const NetworkServices &network;
};

// What the console, its disks and its network are like, in pages that are read
// again every few seconds
class SystemInfoScreen : public Screen
{
  public:
    explicit SystemInfoScreen(const SystemInfoParts &parts);
    void Configure(const Layout *layout);
    void SetFahrenheit(bool on)
    {
        m_pages.SetFahrenheit(on);
    }

    void Run();
    void Draw();

  private:
    void ReadPage();
    void HandleButtons();
    // To the next one, or the one before
    void StepPage(int step);
    ListArea RowsArea() const;
    void DrawLine(const InfoLine &line, int top);

    Renderer &m_ui;
    GamepadInput &m_input;
    const Layout *m_layout;
    InfoPages m_pages;
    int m_index;
    InfoPage m_page;
    DWORD m_read_tick;
    ListView m_list;
    bool m_open;
};

#endif // SYSTEM_INFO_SCREEN_H_
