#ifndef SOCKETS_H_
#define SOCKETS_H_

#include "stop_check.h"
#include <xtl.h>
#include <string>

// On every address, also while old connections of the port are still timing
// out. INVALID_SOCKET if the port can't be opened.
SOCKET OpenListener(unsigned short port);
// Port 0 is any. It may send to everybody. INVALID_SOCKET if it can't be opened.
SOCKET OpenDatagramSocket(unsigned short port);
// The console's. getsockname() only knows 0.0.0.0, even for a connection.
bool GetOwnAddress(unsigned char ip[4]);
// Something to read, a connection to accept, or the end of the connection
bool WaitReadable(SOCKET socket, DWORD milliseconds);
sockaddr_in MakeSocketAddress(const IN_ADDR &address, unsigned short port);
// Calls fail when they would have to wait. For every connection that is written to.
void NeverBlock(SOCKET socket);
// False if there is no answer. It never blocks from here on.
bool ConnectSocket(SOCKET socket, const sockaddr_in &address, const StopCheck &stop);

// Sends to a connection that never blocks. Once it's stopped it doesn't wait any
// more for one that takes nothing.
class SocketWriter
{
  public:
    SocketWriter(SOCKET socket, const StopCheck &stop) : m_socket(socket), m_stop(stop)
    {
    }
    // Everything. False if the connection broke, or took nothing for a while.
    bool Write(const char *data, int size);
    bool Write(const std::string &text);

  private:
    SocketWriter &operator=(const SocketWriter &);

    const SOCKET m_socket;
    const StopCheck &m_stop;
};

#endif // SOCKETS_H_
