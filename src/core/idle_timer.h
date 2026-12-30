#ifndef IDLE_TIMER_H_
#define IDLE_TIMER_H_

// No XDK headers.

#include <stdint.h>

// How long nobody used the console, until it turns itself off. Times are in
// milliseconds, from any clock.
class IdleTimer
{
  public:
    IdleTimer();

    // 0 for never
    void SetLimit(int minutes);
    // Times before the last one change nothing
    void Use(uint32_t now);
    // It's the last minute, or over
    bool IsEnding(uint32_t now) const;
    // 0 when it's over
    int SecondsLeft(uint32_t now) const;

  private:
    uint32_t MillisecondsLeft(uint32_t now) const;

    uint32_t m_limit;
    uint32_t m_last_use;
};

#endif // IDLE_TIMER_H_
