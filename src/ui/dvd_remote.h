#ifndef DVD_REMOTE_H_
#define DVD_REMOTE_H_

#include "music_control.h"
#include "remote_key.h"
#include <xtl.h>

// The Xbox's own DVD remote, with its receiver in any port and at any time.
// Its keys act as a controller's buttons.
class DvdRemote
{
  public:
    DvdRemote();

    // Once per read of the controllers
    void Update();

    // As GamepadInput::DigitalButtons() and AnalogButton()
    int DigitalButtons() const;
    int AnalogButton() const;
    // Play, pause, stop and skip
    MusicControl HeldMusicControl() const;
    // Just pressed, 0 if none
    char TypedDigit() const
    {
        return m_is_new ? RemoteDigit(m_key) : 0;
    }

  private:
    void UpdateConnection();
    void Read();

    HANDLE m_device;
    int m_port;
    DWORD m_packet; // The last one's number
    RemoteKeyHold m_hold;
    int m_key; // Held, a RemoteKey
    bool m_is_new;
};

#endif // DVD_REMOTE_H_
