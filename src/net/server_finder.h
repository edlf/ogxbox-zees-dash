#ifndef SERVER_FINDER_H_
#define SERVER_FINDER_H_

#include "progress_task.h"
#include "remote_servers.h"
#include <vector>

// Asks the network for other Xboxes' FTP servers
class ServerFinder : public ProgressTask
{
  public:
    void Run();
    const std::vector<RemoteServer> &Servers() const
    {
        return m_servers;
    }

  private:
    void ReadAnswer(SOCKET socket);

    std::vector<RemoteServer> m_servers;
};

#endif // SERVER_FINDER_H_
