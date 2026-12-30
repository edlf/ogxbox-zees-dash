#include "remote_requests.h"

RemoteRequests::RemoteRequests()
{
    InitializeCriticalSection(&m_lock);
}

RemoteRequests::~RemoteRequests()
{
    DeleteCriticalSection(&m_lock);
}

bool RemoteRequests::Post(const RemoteRequest &request)
{
    EnterCriticalSection(&m_lock);
    const bool accepted = (m_waiting.kind == REMOTE_NONE);
    if (accepted)
    {
        m_waiting = request;
    }
    LeaveCriticalSection(&m_lock);
    return accepted;
}

RemoteRequest RemoteRequests::Take()
{
    EnterCriticalSection(&m_lock);
    const RemoteRequest taken = m_waiting;
    m_waiting.kind = REMOTE_NONE;
    LeaveCriticalSection(&m_lock);
    return taken;
}

RemoteRequest RemoteRequests::TakeTest()
{
    EnterCriticalSection(&m_lock);
    const bool is_test = (m_waiting.kind == REMOTE_TEST_PRESS || m_waiting.kind == REMOTE_TEST_SCREENSHOT);
    LeaveCriticalSection(&m_lock);
    return is_test ? Take() : RemoteRequest();
}
