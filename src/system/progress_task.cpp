#include "progress_task.h"

ProgressTask::ProgressTask()
    : m_percent(0), m_cancelled(0), m_is_asking(0), m_can_cancel(true), m_is_watched(false), m_goes_on(false), m_answered(CreateEvent(NULL, FALSE, FALSE, NULL))
{
    InitializeCriticalSection(&m_lock);
}

ProgressTask::~ProgressTask()
{
    CloseHandle(m_answered);
    DeleteCriticalSection(&m_lock);
}

std::string ProgressTask::LockedCopy(const std::string &text) const
{
    EnterCriticalSection(&m_lock);
    const std::string copy = text;
    LeaveCriticalSection(&m_lock);
    return copy;
}

void ProgressTask::LockedSet(std::string &text, const std::string &value)
{
    EnterCriticalSection(&m_lock);
    text = value;
    LeaveCriticalSection(&m_lock);
}

std::string ProgressTask::Status() const
{
    return LockedCopy(m_status);
}

void ProgressTask::SetStatus(const std::string &status)
{
    LockedSet(m_status, status);
}

std::string ProgressTask::Pace() const
{
    return LockedCopy(m_pace);
}

void ProgressTask::SetPace(const std::string &pace)
{
    LockedSet(m_pace, pace);
}

std::string ProgressTask::Problem() const
{
    return LockedCopy(m_problem);
}

bool ProgressTask::AskToGoOn(const std::string &problem)
{
    LockedSet(m_problem, problem);
    m_is_asking = 1;
    WaitForSingleObject(m_answered, INFINITE);
    return m_goes_on;
}

void ProgressTask::Answer(bool goes_on)
{
    m_goes_on = goes_on;
    m_is_asking = 0;
    SetEvent(m_answered);
}
