#include "server_finder.h"
#include "ftp_discovery.h"
#include "sockets.h"
#include "text_utils.h"
#include <string.h>

static const DWORD ANSWER_WAIT_MS = 1500;
static const DWORD POLL_MS = 100;
static const size_t ANSWER_MAX = 512;

void ServerFinder::Run()
{
    SetStatus("Asking the network");
    const SOCKET socket = OpenDatagramSocket(0);
    if (socket == INVALID_SOCKET)
    {
        return;
    }
    sockaddr_in everybody;
    memset(&everybody, 0, sizeof(everybody));
    everybody.sin_family = AF_INET;
    everybody.sin_port = htons(DISCOVERY_PORT);
    everybody.sin_addr.s_addr = INADDR_BROADCAST;
    sendto(socket, DISCOVERY_QUESTION, (int)strlen(DISCOVERY_QUESTION), 0, (const sockaddr *)&everybody, sizeof(everybody));

    const DWORD start = GetTickCount();
    while (!IsCancelled() && GetTickCount() - start < ANSWER_WAIT_MS)
    {
        if (WaitReadable(socket, POLL_MS))
        {
            ReadAnswer(socket);
        }
        SetPercent((GetTickCount() - start) * 100 / ANSWER_WAIT_MS);
    }
    closesocket(socket);
}

void ServerFinder::ReadAnswer(SOCKET socket)
{
    char answer[ANSWER_MAX];
    sockaddr_in sender;
    int sender_size = sizeof(sender);
    const int size = recvfrom(socket, answer, sizeof(answer), 0, (sockaddr *)&sender, &sender_size);
    unsigned char own[4];
    const bool is_own = GetOwnAddress(own) && memcmp(own, &sender.sin_addr, sizeof(own)) == 0;
    DiscoveredServer found;
    if (size <= 0 || is_own || !ParseDiscoveryAnswer(std::string(answer, size), found))
    {
        return;
    }
    const unsigned char *ip = (const unsigned char *)&sender.sin_addr;
    RemoteServer server;
    server.host = FormatText("%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
    server.name = found.name.empty() ? server.host : found.name;
    server.port = found.port;
    server.user = found.user;
    server.password = found.password;
    m_servers.push_back(server);
}
