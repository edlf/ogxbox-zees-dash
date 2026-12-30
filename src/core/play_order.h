#ifndef PLAY_ORDER_H_
#define PLAY_ORDER_H_

// Which song comes next. No XDK headers.

#include <vector>

enum RepeatMode
{
    REPEAT_OFF,
    REPEAT_ALL,
    REPEAT_SONG,
    REPEAT_MODE_COUNT
};
// As in Config.json
const char *RepeatModeName(RepeatMode mode);

// The songs of a list, each once: as they are or shuffled
class PlayOrder
{
  public:
    PlayOrder() : m_position(0)
    {
    }
    // Begins with the song first
    void Start(int count, int first);
    // The song that plays stays, and the others come after it in any order. seed
    // picks which.
    void Shuffle(unsigned int seed);
    // From the song that plays on
    void Unshuffle();

    // Not when it's empty
    int Current() const
    {
        return m_songs[m_position];
    }
    // Forward or back by one. False at the end, unless it wraps around.
    bool Step(int step, bool wrap);

  private:
    std::vector<int> m_songs;
    int m_position;
};

#endif // PLAY_ORDER_H_
