#ifndef DISCOVERY_RESPONDER_H_
#define DISCOVERY_RESPONDER_H_

#include <xtl.h>
#include <string>

// Tells the dashboards that ask about the FTP server
class DiscoveryResponder
{
  public:
    DiscoveryResponder();
    ~DiscoveryResponder();

    void Start(const std::string &answer);
    void Stop();
    // Answers those that asked; call it now and then
    void Update();

  private:
    DiscoveryResponder(const DiscoveryResponder &);
    DiscoveryResponder &operator=(const DiscoveryResponder &);

    SOCKET m_socket;
    std::string m_answer;
};

#endif // DISCOVERY_RESPONDER_H_
