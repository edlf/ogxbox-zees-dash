#ifndef CONNECTION_H_
#define CONNECTION_H_

#include "stop_check.h"
#include <xtl.h>
#include <string>

// To another computer, for work on a thread of its own. What fails leaves why in
// Problem(), empty if it was stopped.
class Connection
{
  public:
    Connection();
    ~Connection();

    // host is a name or an address
    bool Open(const std::string &host, int port, const StopCheck &stop);
    bool Open(const IN_ADDR &address, int port, const StopCheck &stop);
    // The next that connects to listener
    bool Accept(SOCKET listener, const StopCheck &stop);
    void Close();
    bool IsOpen() const
    {
        return m_socket != INVALID_SOCKET;
    }

    bool Send(const char *data, int size, const StopCheck &stop);
    // 0 at the end, below 0 if it broke, was stopped, or nothing came for long
    int Receive(char *data, int size, const StopCheck &stop);
    // There is something to receive, or it ended
    bool HasInput() const;

    // The other computer's
    const IN_ADDR &Address() const
    {
        return m_address;
    }
    const std::string &Problem() const
    {
        return m_problem;
    }

  private:
    Connection(const Connection &);
    Connection &operator=(const Connection &);

    bool FindAddress(const std::string &host, IN_ADDR &address, const StopCheck &stop);
    // Always false
    bool Fail(const std::string &problem);

    SOCKET m_socket;
    IN_ADDR m_address;
    std::string m_problem;
};

#endif // CONNECTION_H_
