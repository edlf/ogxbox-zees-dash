#ifndef INFO_PAGES_H_
#define INFO_PAGES_H_

#include "drives.h"
#include "gamepad_input.h"
#include "ide_device.h"
#include "network_services.h"
#include "ui.h"
#include <string>
#include <vector>

struct InfoLine
{
    std::string label;
    std::string value;
    Color color; // The value's
};

struct InfoPage
{
    std::string title;
    std::vector<InfoLine> lines;
};

struct InfoSources
{
    const Renderer &ui;
    const GamepadInput &input;
    const Drives &drives;
    const NetworkServices &network;
};

// What the system information screen shows, read again for every call
class InfoPages
{
  public:
    explicit InfoPages(const InfoSources &sources);

    // Looks for a second hard disk
    void Prepare();
    void SetFahrenheit(bool on)
    {
        m_shows_fahrenheit = on;
    }
    int Count() const
    {
        return (int)m_kinds.size();
    }
    InfoPage Read(int index) const;

  private:
    enum PageKind
    {
        PAGE_DASHBOARD,
        PAGE_CONSOLE,
        PAGE_FIRST_DISK,
        PAGE_SECOND_DISK,
        PAGE_DRIVES,
        PAGE_NETWORK
    };

    InfoPage ReadDashboard() const;
    InfoPage ReadConsole() const;
    InfoPage ReadHardDisk(int disk) const;
    InfoPage ReadDrives() const;
    InfoPage ReadNetwork() const;

    const Renderer &m_ui;
    const GamepadInput &m_input;
    const Drives &m_drives;
    const NetworkServices &m_network;
    bool m_has_second_disk;
    bool m_shows_fahrenheit;
    std::vector<PageKind> m_kinds;
};

#endif // INFO_PAGES_H_
