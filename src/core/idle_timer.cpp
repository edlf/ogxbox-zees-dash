#include "idle_timer.h"

static const uint32_t MS_PER_SECOND = 1000;
static const uint32_t MS_PER_MINUTE = 60 * MS_PER_SECOND;
static const uint32_t WARNING_MS = MS_PER_MINUTE;

IdleTimer::IdleTimer() : m_limit(0), m_last_use(0)
{
}

void IdleTimer::SetLimit(int minutes)
{
    m_limit = (uint32_t)minutes * MS_PER_MINUTE;
}

void IdleTimer::Use(uint32_t now)
{
    const bool is_later = (int32_t)(now - m_last_use) > 0;
    m_last_use = is_later ? now : m_last_use;
}

uint32_t IdleTimer::MillisecondsLeft(uint32_t now) const
{
    const uint32_t passed = now - m_last_use;
    return (passed < m_limit) ? m_limit - passed : 0;
}

// Half of a limit too short for the whole warning
bool IdleTimer::IsEnding(uint32_t now) const
{
    const uint32_t warning = (m_limit / 2 < WARNING_MS) ? m_limit / 2 : WARNING_MS;
    return m_limit != 0 && MillisecondsLeft(now) <= warning;
}

int IdleTimer::SecondsLeft(uint32_t now) const
{
    return (int)((MillisecondsLeft(now) + MS_PER_SECOND - 1) / MS_PER_SECOND);
}
