#include "network_services.h"
#include "console_network.h"
#include "text_utils.h"
#include "translation.h"

static const DWORD UPDATE_INTERVAL_MS = 1000;
static const DWORD CLOCK_RETRY_MS = 5 * 60 * 1000;

NetworkServices::NetworkServices(const Drives &drives, RemoteRequests &requests)
    : m_ftp(drives, requests), m_ftp_wanted(false), m_ftp_failed(false), m_last_update(0), m_clock_wanted(false), m_time_port(0), m_clock_tick(0)
{
}

void NetworkServices::Start(const FtpSettings &settings)
{
    m_network.Start();
    Restart(settings);
}

void NetworkServices::Restart(const FtpSettings &settings)
{
    m_ftp.Stop();
    m_settings = settings;
    m_ftp_wanted = settings.enabled;
    m_ftp_failed = false;
}

void NetworkServices::SetFtpWanted(bool wanted)
{
    m_ftp_wanted = wanted;
    if (!wanted)
    {
        m_ftp.Stop();
    }
}

void NetworkServices::StopFtpForNow()
{
    m_ftp.Stop();
}

void NetworkServices::UseSavedAddress()
{
    m_ftp.Stop();
    m_clock.Stop();
    ApplySavedNetSettings();
}

void NetworkServices::SyncClock(const DashPreferences &preferences)
{
    m_clock.Stop();
    m_clock_wanted = preferences.sync_clock;
    m_time_server = preferences.time_server;
    m_time_port = preferences.time_port;
    m_clock_tick = 0;
}

void NetworkServices::UpdateClockSync()
{
    if (!m_clock_wanted || !m_network.HasAddress())
    {
        return;
    }
    const DWORD now = GetTickCount();
    switch (m_clock.Update())
    {
    case NtpClient::DONE:
        m_clock_wanted = false;
        break;
    case NtpClient::FAILED:
        m_clock.Stop();
        m_clock_tick = now;
        break;
    case NtpClient::IDLE:
        if (m_clock_tick == 0 || now - m_clock_tick >= CLOCK_RETRY_MS)
        {
            m_clock.Start(m_time_server, m_time_port);
        }
        break;
    default:
        break;
    }
}

void NetworkServices::Update()
{
    UpdateClockSync();
    const DWORD now = GetTickCount();
    if (now - m_last_update < UPDATE_INTERVAL_MS)
    {
        return;
    }
    m_last_update = now;
    m_network.Update();
    if (m_ftp_wanted && m_network.HasAddress() && !m_ftp.IsRunning())
    {
        m_ftp_failed = !m_ftp.Start(m_settings);
    }
}

std::string NetworkServices::DescribeAddress() const
{
    if (m_network.HasAddress())
    {
        return m_network.Address();
    }
    return Network::IsCableConnected() ? Translated("waiting for an address") : Translated("no cable");
}

std::string NetworkServices::DescribeFtp() const
{
    if (m_ftp.IsRunning())
    {
        const int connections = m_ftp.ConnectionCount();
        return (connections == 0) ? Translated("on") : FormatText(Translated("on, %d connected"), connections);
    }
    return m_ftp_failed   ? FormatText(Translated("port %d can't be opened"), m_settings.port)
           : m_ftp_wanted ? Translated("waiting for the network")
                          : Translated("off");
}
