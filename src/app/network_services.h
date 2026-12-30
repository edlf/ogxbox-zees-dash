#ifndef NETWORK_SERVICES_H_
#define NETWORK_SERVICES_H_

#include "dash_config.h"
#include "ftp_server.h"
#include "network.h"
#include "ntp_client.h"
#include <string>

// The network, and what needs its address: the FTP server and setting the clock
class NetworkServices
{
  public:
    NetworkServices(const Drives &drives, RemoteRequests &requests);

    void Start(const FtpSettings &settings);
    // Sets the clock once there is an address, if that is wanted
    void SyncClock(const DashPreferences &preferences);
    // Call it every frame
    void Update();

    // Stops the server; Update() starts it again with these
    void Restart(const FtpSettings &settings);
    void SetFtpWanted(bool wanted);
    // After the console's own network settings changed
    void UseSavedAddress();
    // Until the next Update(), e.g. to change the drives
    void StopFtpForNow();

    bool HasAddress() const
    {
        return m_network.HasAddress();
    }
    bool IsFtpInUse() const
    {
        return m_ftp.ConnectionCount() > 0;
    }
    bool IsFtpTransferring(FtpDirection direction) const
    {
        return m_ftp.IsTransferring(direction);
    }
    std::string DescribeAddress() const;
    std::string DescribeFtp() const;

  private:
    void UpdateClockSync();

    Network m_network;
    FtpServer m_ftp;
    FtpSettings m_settings;
    bool m_ftp_wanted;
    bool m_ftp_failed; // The port couldn't be opened
    DWORD m_last_update;

    NtpClient m_clock;
    bool m_clock_wanted; // And not set yet
    std::string m_time_server;
    int m_time_port;
    DWORD m_clock_tick; // Of the last try that failed, 0 if none did
};

#endif // NETWORK_SERVICES_H_
