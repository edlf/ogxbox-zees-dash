#ifndef FTP_SERVER_H_
#define FTP_SERVER_H_

#include "dash_config.h"
#include "discovery_responder.h"
#include "drives.h"
#include "remote_requests.h"
#include "stop_check.h"
#include <xtl.h>
#include <vector>

enum FtpDirection
{
    FTP_SENDING,
    FTP_RECEIVING,
    FTP_DIRECTION_COUNT
};

class FtpServer : public StopCheck
{
  public:
    FtpServer(const Drives &drives, RemoteRequests &requests);
    ~FtpServer();

    // False if the port can't be opened
    bool Start(const FtpSettings &settings);
    // Ends every connection and waits for them
    void Stop();
    bool IsRunning() const
    {
        return m_listener != INVALID_SOCKET;
    }
    int ConnectionCount() const
    {
        return (int)m_connections;
    }

    // A file, for any of the clients
    bool IsTransferring(FtpDirection direction) const
    {
        return m_transfers[direction] > 0;
    }

    // For the sessions, on their own threads
    void BeginTransfer(FtpDirection direction)
    {
        InterlockedIncrement((LPLONG)&m_transfers[direction]);
    }
    void EndTransfer(FtpDirection direction)
    {
        InterlockedDecrement((LPLONG)&m_transfers[direction]);
    }
    const FtpSettings &Settings() const
    {
        return m_settings;
    }
    const Drives &DriveMap() const
    {
        return m_drives;
    }
    RemoteRequests &Requests()
    {
        return m_requests;
    }
    // A listener on a port of the passive range nobody else has, or INVALID_SOCKET
    SOCKET OpenPassive(int &port);
    void ClosePassive(SOCKET listener, int port);
    // Its sessions end
    bool IsStopped() const
    {
        return m_stopping != 0;
    }

  private:
    FtpServer(const FtpServer &);
    FtpServer &operator=(const FtpServer &);

    static DWORD WINAPI ListenThread(LPVOID parameter);
    static DWORD WINAPI SessionThread(LPVOID parameter);
    void Listen();
    void StartSession(SOCKET client);
    bool IsPassivePortTaken(int port) const;
    std::string DiscoveryAnswer() const;

    const Drives &m_drives;
    RemoteRequests &m_requests;
    FtpSettings m_settings; // Only changes while stopped
    SOCKET m_listener;
    DiscoveryResponder m_discovery;
    HANDLE m_listen_thread;
    volatile LONG m_stopping;
    volatile LONG m_connections;
    volatile LONG m_transfers[FTP_DIRECTION_COUNT]; // Going on
    CRITICAL_SECTION m_passive_lock; // Guards m_passive_ports
    std::vector<int> m_passive_ports; // Being listened on
};

#endif // FTP_SERVER_H_
