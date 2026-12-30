#include "ftp_server.h"
#include "console_name.h"
#include "ftp_discovery.h"
#include "ftp_session.h"
#include "sockets.h"
#include <algorithm>

static const DWORD FTP_THREAD_STACK = 64 * 1024;
static const DWORD POLL_MS = 250;
static const DWORD NO_SOCKET_PAUSE_MS = 50;
static const int PASSIVE_PORT_TRIES = 50;

struct SessionStart
{
    FtpServer *server;
    volatile LONG *connections;
    SOCKET client;
};

FtpServer::FtpServer(const Drives &drives, RemoteRequests &requests)
    : m_drives(drives), m_requests(requests), m_listener(INVALID_SOCKET), m_listen_thread(NULL), m_stopping(0), m_connections(0)
{
    m_transfers[FTP_SENDING] = 0;
    m_transfers[FTP_RECEIVING] = 0;
    InitializeCriticalSection(&m_passive_lock);
}

FtpServer::~FtpServer()
{
    Stop();
    DeleteCriticalSection(&m_passive_lock);
}

bool FtpServer::Start(const FtpSettings &settings)
{
    Stop();
    m_settings = settings;
    m_listener = OpenListener((unsigned short)settings.port);
    if (m_listener == INVALID_SOCKET)
    {
        return false;
    }
    if (m_settings.is_discoverable)
    {
        m_discovery.Start(DiscoveryAnswer());
    }
    m_stopping = 0;
    m_listen_thread = CreateThread(NULL, FTP_THREAD_STACK, ListenThread, this, 0, NULL);
    if (m_listen_thread == NULL)
    {
        m_discovery.Stop();
        closesocket(m_listener);
        m_listener = INVALID_SOCKET;
        return false;
    }
    return true;
}

std::string FtpServer::DiscoveryAnswer() const
{
    const DiscoveredServer server = {ReadConsoleName(), m_settings.user, m_settings.password, m_settings.port, m_settings.allow_boost};
    return FormatDiscoveryAnswer(server);
}

// Sessions look at IsStopped() at least every POLL_MS
void FtpServer::Stop()
{
    if (m_listener == INVALID_SOCKET)
    {
        return;
    }
    m_stopping = 1;
    WaitForSingleObject(m_listen_thread, INFINITE);
    CloseHandle(m_listen_thread);
    m_discovery.Stop();
    m_listen_thread = NULL;
    while (m_connections > 0)
    {
        Sleep(10);
    }
    closesocket(m_listener);
    m_listener = INVALID_SOCKET;
}

DWORD WINAPI FtpServer::ListenThread(LPVOID parameter)
{
    static_cast<FtpServer *>(parameter)->Listen();
    return 0;
}

void FtpServer::Listen()
{
    while (!IsStopped())
    {
        m_discovery.Update();
        if (WaitReadable(m_listener, POLL_MS))
        {
            const SOCKET client = accept(m_listener, NULL, NULL);
            if (client != INVALID_SOCKET)
            {
                NeverBlock(client);
                StartSession(client);
            }
            else
            {
                Sleep(NO_SOCKET_PAUSE_MS);
            }
        }
    }
}

void FtpServer::StartSession(SOCKET client)
{
    if (m_connections >= m_settings.max_users)
    {
        SocketWriter(client, *this).Write("421 Too many users are connected, please try again later.\r\n");
        closesocket(client);
        return;
    }
    SessionStart *start = new SessionStart;
    start->server = this;
    start->connections = &m_connections;
    start->client = client;
    InterlockedIncrement((LPLONG)&m_connections);
    HANDLE thread = CreateThread(NULL, FTP_THREAD_STACK, SessionThread, start, 0, NULL);
    if (thread == NULL)
    {
        InterlockedDecrement((LPLONG)&m_connections);
        closesocket(client);
        delete start;
        return;
    }
    CloseHandle(thread);
}

DWORD WINAPI FtpServer::SessionThread(LPVOID parameter)
{
    const SessionStart start = *static_cast<SessionStart *>(parameter);
    delete static_cast<SessionStart *>(parameter);
    {
        FtpSession session(*start.server, start.client);
        session.Run();
    }
    InterlockedDecrement((LPLONG)start.connections);
    return 0;
}

bool FtpServer::IsPassivePortTaken(int port) const
{
    return port == m_settings.port || std::find(m_passive_ports.begin(), m_passive_ports.end(), port) != m_passive_ports.end();
}

// From a random port of the range on. Listeners share a port if asked to, so
// the taken ones are remembered here.
SOCKET FtpServer::OpenPassive(int &port)
{
    const int first = m_settings.first_passive_port;
    const int count = m_settings.last_passive_port - first + 1;
    unsigned int random = 0;
    XNetRandom((BYTE *)&random, sizeof(random));

    SOCKET listener = INVALID_SOCKET;
    EnterCriticalSection(&m_passive_lock);
    for (int i = 0; i < count && i < PASSIVE_PORT_TRIES && listener == INVALID_SOCKET; i++)
    {
        port = first + (int)((random % count + i) % count);
        if (!IsPassivePortTaken(port))
        {
            listener = OpenListener((unsigned short)port);
        }
    }
    if (listener != INVALID_SOCKET)
    {
        m_passive_ports.push_back(port);
    }
    LeaveCriticalSection(&m_passive_lock);
    return listener;
}

void FtpServer::ClosePassive(SOCKET listener, int port)
{
    EnterCriticalSection(&m_passive_lock);
    closesocket(listener);
    m_passive_ports.erase(std::find(m_passive_ports.begin(), m_passive_ports.end(), port));
    LeaveCriticalSection(&m_passive_lock);
}
