#include "sockets.h"
#include <string.h>

static const DWORD POLL_MS = 50;
static const DWORD CONNECT_LIMIT_MS = 15 * 1000;
static const DWORD SEND_LIMIT_MS = 60 * 1000;

sockaddr_in MakeSocketAddress(const IN_ADDR &address, unsigned short port)
{
    sockaddr_in made;
    memset(&made, 0, sizeof(made));
    made.sin_family = AF_INET;
    made.sin_port = htons(port);
    made.sin_addr = address;
    return made;
}

static bool bind_to_port(SOCKET socket, unsigned short port)
{
    IN_ADDR any;
    any.s_addr = INADDR_ANY;
    const sockaddr_in address = MakeSocketAddress(any, port);
    return bind(socket, (const sockaddr *)&address, sizeof(address)) == 0;
}

SOCKET OpenListener(unsigned short port)
{
    const SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET)
    {
        return INVALID_SOCKET;
    }
    const BOOL reuse = TRUE;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof(reuse));
    if (!bind_to_port(listener, port) || listen(listener, 4) != 0)
    {
        closesocket(listener);
        return INVALID_SOCKET;
    }
    return listener;
}

SOCKET OpenDatagramSocket(unsigned short port)
{
    const SOCKET datagrams = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    const BOOL enabled = TRUE;
    if (datagrams != INVALID_SOCKET &&
        (setsockopt(datagrams, SOL_SOCKET, SO_BROADCAST, (const char *)&enabled, sizeof(enabled)) != 0 || !bind_to_port(datagrams, port)))
    {
        closesocket(datagrams);
        return INVALID_SOCKET;
    }
    return datagrams;
}

bool GetOwnAddress(unsigned char ip[4])
{
    XNADDR address;
    const DWORD status = XNetGetTitleXnAddr(&address);
    memcpy(ip, &address.ina, 4);
    return status != XNET_GET_XNADDR_PENDING && address.ina.s_addr != 0;
}

bool WaitReadable(SOCKET socket, DWORD milliseconds)
{
    fd_set sockets;
    FD_ZERO(&sockets);
    FD_SET(socket, &sockets);
    timeval timeout;
    timeout.tv_sec = milliseconds / 1000;
    timeout.tv_usec = (milliseconds % 1000) * 1000;
    return select(0, &sockets, NULL, NULL, &timeout) != 0;
}

// True once it can take more, which a refused connection never can
static bool wait_writable(SOCKET socket, DWORD milliseconds, bool &is_refused)
{
    fd_set writable;
    fd_set refused;
    FD_ZERO(&writable);
    FD_ZERO(&refused);
    FD_SET(socket, &writable);
    FD_SET(socket, &refused);
    timeval timeout = {0, (long)milliseconds * 1000};
    is_refused = select(0, NULL, &writable, &refused, &timeout) < 0 || FD_ISSET(socket, &refused) != 0;
    return !is_refused && FD_ISSET(socket, &writable) != 0;
}

void NeverBlock(SOCKET socket)
{
    u_long is_on = 1;
    ioctlsocket(socket, FIONBIO, &is_on);
}

bool ConnectSocket(SOCKET socket, const sockaddr_in &address, const StopCheck &stop)
{
    NeverBlock(socket);
    bool is_connected = connect(socket, (const sockaddr *)&address, sizeof(address)) == 0;
    bool is_refused = !is_connected && WSAGetLastError() != WSAEWOULDBLOCK;
    const DWORD start = GetTickCount();
    while (!is_connected && !is_refused && !stop.IsStopped() && GetTickCount() - start < CONNECT_LIMIT_MS)
    {
        is_connected = wait_writable(socket, POLL_MS, is_refused);
    }
    return is_connected;
}

bool SocketWriter::Write(const char *data, int size)
{
    DWORD last_sent = GetTickCount();
    bool is_broken = false;
    while (size > 0 && !is_broken)
    {
        const int sent = send(m_socket, data, size, 0);
        if (sent > 0)
        {
            data += sent;
            size -= sent;
            last_sent = GetTickCount();
        }
        else if (sent == 0 || WSAGetLastError() != WSAEWOULDBLOCK || m_stop.IsStopped() || GetTickCount() - last_sent > SEND_LIMIT_MS)
        {
            is_broken = true;
        }
        else
        {
            wait_writable(m_socket, POLL_MS, is_broken);
        }
    }
    return !is_broken;
}

bool SocketWriter::Write(const std::string &text)
{
    return Write(text.data(), (int)text.size());
}
