#include "play_order.h"
#include <algorithm>

const char *RepeatModeName(RepeatMode mode)
{
    static const char *const names[REPEAT_MODE_COUNT] = {"off", "all", "song"};
    return names[mode];
}

void PlayOrder::Start(int count, int first)
{
    m_songs.resize(count);
    for (int i = 0; i < count; i++)
    {
        m_songs[i] = i;
    }
    m_position = first;
}

static unsigned int next_random(unsigned int &seed)
{
    seed = seed * 1664525 + 1013904223;
    return seed >> 16;
}

void PlayOrder::Shuffle(unsigned int seed)
{
    if (m_songs.empty())
    {
        return;
    }
    std::swap(m_songs[0], m_songs[m_position]);
    m_position = 0;
    for (size_t i = m_songs.size() - 1; i > 1; i--)
    {
        std::swap(m_songs[i], m_songs[1 + next_random(seed) % i]);
    }
}

void PlayOrder::Unshuffle()
{
    if (!m_songs.empty())
    {
        Start((int)m_songs.size(), Current());
    }
}

bool PlayOrder::Step(int step, bool wrap)
{
    const int count = (int)m_songs.size();
    const int next = m_position + step;
    if (count == 0 || (!wrap && (next < 0 || next >= count)))
    {
        return false;
    }
    m_position = (next + count) % count;
    return true;
}
