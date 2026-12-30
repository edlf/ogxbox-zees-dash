#include "ntp_client.h"
#include "console_clock.h"
#include "sockets.h"
#include "translation.h"
#include <string.h>

static const int TRY_COUNT = 3;
static const DWORD ANSWER_WAIT_MS = 2000;
static const DWORD TASK_STEP_MS = 10;
static const unsigned long long FILETIME_PER_MS = 10000ULL;

NtpClient::NtpClient() : m_state(IDLE), m_port(0), m_lookup(NULL), m_socket(INVALID_SOCKET), m_tries(0), m_asked_tick(0)
{
}

NtpClient::~NtpClient()
{
    Stop();
}

void NtpClient::Stop()
{
    if (m_lookup != NULL)
    {
        XNetDnsRelease(m_lookup);
        m_lookup = NULL;
    }
    if (m_socket != INVALID_SOCKET)
    {
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
    }
    m_state = IDLE;
}

NtpClient::State NtpClient::Fail(const std::string &problem)
{
    Stop();
    m_problem = problem;
    m_state = FAILED;
    return m_state;
}

void NtpClient::Start(const std::string &server, int port)
{
    Stop();
    m_port = port;
    m_tries = 0;
    IN_ADDR address;
    address.s_addr = inet_addr(server.c_str());
    if (address.s_addr != INADDR_NONE)
    {
        m_state = Connect(address);
    }
    else if (XNetDnsLookup(server.c_str(), NULL, &m_lookup) != 0)
    {
        m_lookup = NULL;
        Fail(Translated("The time server's name can't be looked up."));
    }
    else
    {
        m_state = FINDING;
    }
}

NtpClient::State NtpClient::Update()
{
    if (m_state == FINDING)
    {
        m_state = Find();
    }
    else if (m_state == ASKING)
    {
        m_state = Listen();
    }
    return m_state;
}

NtpClient::State NtpClient::Find()
{
    if (m_lookup->iStatus == WSAEINPROGRESS)
    {
        return FINDING;
    }
    if (m_lookup->iStatus != 0 || m_lookup->cina == 0)
    {
        return Fail(Translated("The time server wasn't found."));
    }
    return Connect(m_lookup->aina[0]);
}

// Connected, so only the server's own packets arrive
NtpClient::State NtpClient::Connect(const IN_ADDR &address)
{
    sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons((unsigned short)m_port);
    server.sin_addr = address;
    m_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (m_socket == INVALID_SOCKET || connect(m_socket, (sockaddr *)&server, sizeof(server)) != 0)
    {
        return Fail(Translated("The time server can't be reached."));
    }
    return Ask();
}

NtpClient::State NtpClient::Ask()
{
    if (m_tries == TRY_COUNT)
    {
        return Fail(Translated("The time server didn't answer."));
    }
    m_tries++;
    XNetRandom(m_cookie, sizeof(m_cookie));
    unsigned char request[NTP_PACKET_SIZE];
    MakeNtpRequest(m_cookie, request);
    m_asked_tick = GetTickCount();
    // A failed one counts as not answered: it's tried again after the wait
    send(m_socket, (const char *)request, sizeof(request), 0);
    return ASKING;
}

NtpClient::State NtpClient::Listen()
{
    const DWORD waited = GetTickCount() - m_asked_tick;
    if (!WaitReadable(m_socket, 0))
    {
        return (waited < ANSWER_WAIT_MS) ? ASKING : Ask();
    }
    unsigned char reply[NTP_PACKET_SIZE];
    const int size = recv(m_socket, (char *)reply, sizeof(reply), 0);
    unsigned long long time;
    if (!ReadNtpReply(reply, size, m_cookie, time))
    {
        return (waited < ANSWER_WAIT_MS) ? ASKING : Ask();
    }
    // It was sent about halfway through the wait
    if (!SetUtcClock(time + waited * FILETIME_PER_MS / 2))
    {
        return Fail(Translated("The clock can't be set."));
    }
    Stop();
    return DONE;
}

ClockSyncTask::ClockSyncTask(const std::string &server, int port) : m_server(server), m_port(port)
{
}

void ClockSyncTask::Run()
{
    SetStatus(Say("Asking %1", m_server));
    NtpClient client;
    client.Start(m_server, m_port);
    NtpClient::State state = client.Update();
    while ((state == NtpClient::FINDING || state == NtpClient::ASKING) && !IsCancelled())
    {
        Sleep(TASK_STEP_MS);
        state = client.Update();
    }
    m_problem = (state == NtpClient::FAILED) ? client.Problem() : "";
}
