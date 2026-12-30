#ifndef NTP_CLIENT_H_
#define NTP_CLIENT_H_

#include "ntp_packet.h"
#include "progress_task.h"
#include <xtl.h>
#include <string>

// Sets the console's clock from a time server. Update() never waits.
class NtpClient
{
  public:
    enum State
    {
        IDLE,
        FINDING, // The server's address
        ASKING,
        DONE,
        FAILED
    };

    NtpClient();
    ~NtpClient();

    // server is a name or an address
    void Start(const std::string &server, int port);
    void Stop();
    // Call it often while it's FINDING or ASKING
    State Update();
    // Once it's FAILED
    const std::string &Problem() const
    {
        return m_problem;
    }

  private:
    NtpClient(const NtpClient &);
    NtpClient &operator=(const NtpClient &);

    State Fail(const std::string &problem);
    State Find();
    State Connect(const IN_ADDR &address);
    State Ask();
    State Listen();

    State m_state;
    std::string m_problem;
    int m_port;
    XNDNS *m_lookup;
    SOCKET m_socket;
    int m_tries;
    DWORD m_asked_tick;
    unsigned char m_cookie[NTP_COOKIE_SIZE];
};

// The same while somebody waits for it
class ClockSyncTask : public ProgressTask
{
  public:
    ClockSyncTask(const std::string &server, int port);
    void Run();
    // Empty if the clock was set
    const std::string &Problem() const
    {
        return m_problem;
    }

  private:
    std::string m_server;
    int m_port;
    std::string m_problem;
};

#endif // NTP_CLIENT_H_
