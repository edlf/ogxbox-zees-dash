#include "ftp_data_port.h"
#include "sockets.h"
#include <string.h>

static const DWORD POLL_MS = 250;
static const DWORD CONNECT_LIMIT_MS = 15 * 1000;

FtpDataPort::FtpDataPort(FtpServer &server) : m_server(server), m_listener(INVALID_SOCKET), m_port(0)
{
    memset(&m_client, 0, sizeof(m_client));
}

FtpDataPort::~FtpDataPort()
{
    Close();
}

void FtpDataPort::Close()
{
    if (m_listener != INVALID_SOCKET)
    {
        m_server.ClosePassive(m_listener, m_port);
        m_listener = INVALID_SOCKET;
    }
    m_client.port = 0;
}

int FtpDataPort::Listen()
{
    Close();
    m_listener = m_server.OpenPassive(m_port);
    return (m_listener != INVALID_SOCKET) ? m_port : 0;
}

void FtpDataPort::UseClient(const FtpAddress &address)
{
    Close();
    m_client = address;
}

SOCKET FtpDataPort::Open()
{
    const SOCKET data = (m_listener != INVALID_SOCKET) ? Accept() : Connect();
    if (data != INVALID_SOCKET)
    {
        NeverBlock(data);
    }
    Close();
    return data;
}

SOCKET FtpDataPort::Accept()
{
    const DWORD start = GetTickCount();
    while (!m_server.IsStopped() && GetTickCount() - start < CONNECT_LIMIT_MS)
    {
        if (WaitReadable(m_listener, POLL_MS))
        {
            return accept(m_listener, NULL, NULL);
        }
    }
    return INVALID_SOCKET;
}

SOCKET FtpDataPort::Connect()
{
    const SOCKET data = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    IN_ADDR address;
    memcpy(&address, m_client.ip, sizeof(m_client.ip));
    if (data != INVALID_SOCKET && !ConnectSocket(data, MakeSocketAddress(address, m_client.port), m_server))
    {
        closesocket(data);
        return INVALID_SOCKET;
    }
    return data;
}
