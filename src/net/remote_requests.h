#ifndef REMOTE_REQUESTS_H_
#define REMOTE_REQUESTS_H_

#include <xtl.h>
#include <string>

enum RemoteRequestKind
{
    REMOTE_NONE,
    REMOTE_LAUNCH, // argument is the xbe
    REMOTE_REBOOT,
    REMOTE_POWER_CYCLE,
    REMOTE_SHUTDOWN,
    REMOTE_DASHBOARD,
    REMOTE_TRAY_OPEN,
    REMOTE_TRAY_CLOSE,
    REMOTE_FTP_RESET,
    REMOTE_FTP_STOP,
    REMOTE_NET_RESET,
    REMOTE_TEST_PRESS,     // Test builds: argument is a button
    REMOTE_TEST_SCREENSHOT // Test builds: argument is the file
};

struct RemoteRequest
{
    RemoteRequest() : kind(REMOTE_NONE)
    {
    }
    RemoteRequestKind kind;
    std::string argument;
};

// What FTP clients ask of the dashboard, for the main thread to do
class RemoteRequests
{
  public:
    RemoteRequests();
    ~RemoteRequests();

    // False if the last one wasn't taken yet
    bool Post(const RemoteRequest &request);
    // kind is REMOTE_NONE if there is none
    RemoteRequest Take();
    // Only if it's one of the tests'
    RemoteRequest TakeTest();

  private:
    RemoteRequests(const RemoteRequests &);
    RemoteRequests &operator=(const RemoteRequests &);

    CRITICAL_SECTION m_lock;
    RemoteRequest m_waiting;
};

#endif // REMOTE_REQUESTS_H_
