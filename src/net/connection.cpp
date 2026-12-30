#include "connection.h"
#include "sockets.h"
#include "translation.h"

static const DWORD POLL_MS = 50;
static const DWORD CONNECT_LIMIT_MS = 15 * 1000;
static const DWORD RECEIVE_LIMIT_MS = 30 * 1000;

Connection::Connection() : m_socket(INVALID_SOCKET)
{
    m_address.s_addr = 0;
}

Connection::~Connection()
{
    Close();
}

void Connection::Close()
{
    if (m_socket != INVALID_SOCKET)
    {
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
    }
}

bool Connection::Fail(const std::string &problem)
{
    m_problem = problem;
    return false;
}

bool Connection::Open(const std::string &host, int port, const StopCheck &stop)
{
    IN_ADDR address;
    return FindAddress(host, address, stop) && Open(address, port, stop);
}

bool Connection::FindAddress(const std::string &host, IN_ADDR &address, const StopCheck &stop)
{
    address.s_addr = inet_addr(host.c_str());
    if (address.s_addr != INADDR_NONE)
    {
        return true;
    }
    XNDNS *lookup = NULL;
    if (XNetDnsLookup(host.c_str(), NULL, &lookup) != 0)
    {
        return Fail(Say("%1 can't be looked up.", host));
    }
    while (lookup->iStatus == WSAEINPROGRESS && !stop.IsStopped())
    {
        Sleep(POLL_MS);
    }
    const bool is_found = lookup->iStatus == 0 && lookup->cina > 0;
    if (is_found)
    {
        address = lookup->aina[0];
    }
    XNetDnsRelease(lookup);
    return is_found || Fail(stop.IsStopped() ? "" : Say("%1 wasn't found.", host));
}

bool Connection::Open(const IN_ADDR &address, int port, const StopCheck &stop)
{
    Close();
    m_address = address;
    m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_socket == INVALID_SOCKET)
    {
        return Fail(Translated("There are too many connections."));
    }
    if (!ConnectSocket(m_socket, MakeSocketAddress(address, (unsigned short)port), stop))
    {
        Close();
        return Fail(stop.IsStopped() ? "" : Translated("The server can't be reached."));
    }
    return true;
}

bool Connection::Accept(SOCKET listener, const StopCheck &stop)
{
    Close();
    const DWORD start = GetTickCount();
    while (!stop.IsStopped() && GetTickCount() - start < CONNECT_LIMIT_MS)
    {
        if (WaitReadable(listener, POLL_MS))
        {
            m_socket = accept(listener, NULL, NULL);
            NeverBlock(m_socket);
            return m_socket != INVALID_SOCKET || Fail(Translated("The connection broke."));
        }
    }
    return Fail(stop.IsStopped() ? "" : Translated("The server didn't connect."));
}

bool Connection::Send(const char *data, int size, const StopCheck &stop)
{
    return SocketWriter(m_socket, stop).Write(data, size) || Fail(stop.IsStopped() ? "" : Translated("The connection broke."));
}

int Connection::Receive(char *data, int size, const StopCheck &stop)
{
    const DWORD start = GetTickCount();
    while (!stop.IsStopped() && GetTickCount() - start < RECEIVE_LIMIT_MS)
    {
        if (WaitReadable(m_socket, POLL_MS))
        {
            const int received = recv(m_socket, data, size, 0);
            if (received < 0)
            {
                Fail(Translated("The connection broke."));
            }
            return received;
        }
    }
    Fail(stop.IsStopped() ? "" : Translated("The server doesn't answer."));
    return -1;
}

bool Connection::HasInput() const
{
    return WaitReadable(m_socket, 0);
}
