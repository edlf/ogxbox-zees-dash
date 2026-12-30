#ifndef FRAME_CLOCK_H_
#define FRAME_CLOCK_H_

#include <xtl.h>

// How far something moves in a frame, the same whatever the refresh rate
class FrameClock
{
  public:
    FrameClock() : m_tick(GetTickCount())
    {
    }
    // Since the last call. Never long, so nothing jumps after a pause.
    FLOAT NextSeconds()
    {
        const DWORD now = GetTickCount();
        const DWORD elapsed = now - m_tick;
        m_tick = now;
        return (elapsed < MAX_MS ? elapsed : MAX_MS) / 1000.0f;
    }

  private:
    static const DWORD MAX_MS = 100;
    DWORD m_tick;
};

#endif // FRAME_CLOCK_H_
