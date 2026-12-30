#include "discovery_responder.h"
#include "ftp_discovery.h"
#include "sockets.h"

static const size_t QUESTION_MAX = 64;
static const int ANSWERS_AT_ONCE = 8;

DiscoveryResponder::DiscoveryResponder() : m_socket(INVALID_SOCKET)
{
}

DiscoveryResponder::~DiscoveryResponder()
{
    Stop();
}

void DiscoveryResponder::Start(const std::string &answer)
{
    Stop();
    m_answer = answer;
    m_socket = OpenDatagramSocket(DISCOVERY_PORT);
}

void DiscoveryResponder::Stop()
{
    if (m_socket != INVALID_SOCKET)
    {
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
    }
}

void DiscoveryResponder::Update()
{
    for (int i = 0; i < ANSWERS_AT_ONCE && m_socket != INVALID_SOCKET && WaitReadable(m_socket, 0); i++)
    {
        char question[QUESTION_MAX];
        sockaddr_in sender;
        int sender_size = sizeof(sender);
        const int size = recvfrom(m_socket, question, sizeof(question), 0, (sockaddr *)&sender, &sender_size);
        if (size > 0 && std::string(question, size).find(DISCOVERY_QUESTION) == 0)
        {
            sendto(m_socket, m_answer.data(), (int)m_answer.size(), 0, (const sockaddr *)&sender, sizeof(sender));
        }
    }
}
