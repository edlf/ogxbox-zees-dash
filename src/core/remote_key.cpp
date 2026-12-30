#include "remote_key.h"

static const uint32_t RELEASED_AFTER_MS = 150; // Repeats come about every 65

char RemoteDigit(int key)
{
    return (key >= REMOTE_KEY_9 && key <= REMOTE_KEY_0) ? (char)('0' + REMOTE_KEY_0 - key) : 0;
}

RemoteKeyHold::RemoteKeyHold() : m_key(REMOTE_KEY_NONE), m_report_time(0)
{
}

void RemoteKeyHold::Report(int key, uint32_t now)
{
    m_key = key;
    m_report_time = now;
}

int RemoteKeyHold::Held(uint32_t now) const
{
    return (now - m_report_time < RELEASED_AFTER_MS) ? m_key : REMOTE_KEY_NONE;
}
