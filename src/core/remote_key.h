#ifndef REMOTE_KEY_H_
#define REMOTE_KEY_H_

// No XDK headers

#include <stdint.h>

// What the DVD remote's receiver calls its keys
enum RemoteKey
{
    REMOTE_KEY_NONE = 0,
    REMOTE_KEY_SELECT = 0x0B,
    REMOTE_KEY_UP = 0xA6,
    REMOTE_KEY_DOWN = 0xA7,
    REMOTE_KEY_RIGHT = 0xA8,
    REMOTE_KEY_LEFT = 0xA9,
    REMOTE_KEY_INFO = 0xC3,
    REMOTE_KEY_9 = 0xC6, // Down to 0, which is the highest
    REMOTE_KEY_0 = 0xCF,
    REMOTE_KEY_DISPLAY = 0xD5,
    REMOTE_KEY_BACK = 0xD8,
    REMOTE_KEY_SKIP_BACK = 0xDD,
    REMOTE_KEY_SKIP_FORWARD = 0xDF,
    REMOTE_KEY_STOP = 0xE0,
    REMOTE_KEY_REVERSE = 0xE2,
    REMOTE_KEY_FORWARD = 0xE3,
    REMOTE_KEY_TITLE = 0xE5,
    REMOTE_KEY_PAUSE = 0xE6,
    REMOTE_KEY_PLAY = 0xEA,
    REMOTE_KEY_MENU = 0xF7
};

// '0' to '9', 0 for the other keys
char RemoteDigit(int key);

// The receiver repeats a key while it's held, but never tells about its release
class RemoteKeyHold
{
  public:
    RemoteKeyHold();

    // Something arrived. now is in milliseconds.
    void Report(int key, uint32_t now);
    // REMOTE_KEY_NONE once nothing arrived for a while
    int Held(uint32_t now) const;

  private:
    int m_key;
    uint32_t m_report_time;
};

#endif // REMOTE_KEY_H_
