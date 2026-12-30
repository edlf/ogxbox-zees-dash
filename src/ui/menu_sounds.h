#ifndef MENU_SOUNDS_H_
#define MENU_SOUNDS_H_

#include "gamepad_input.h"
#include <dsound.h>

// A short tone for each button that is pressed
class MenuSounds : public PressListener
{
  public:
    MenuSounds();
    ~MenuSounds();

    // Percent, 0 for none
    void SetVolume(int percent);
    // With the current volume, to hear it
    void PlayExample();
    void OnPress(int digital_buttons, int analog_button);

  private:
    enum Sound
    {
        SOUND_MOVE,
        SOUND_SELECT,
        SOUND_BACK,
        SOUND_COUNT
    };

    MenuSounds(const MenuSounds &);
    MenuSounds &operator=(const MenuSounds &);

    void Create();
    void Play(Sound sound);

    int m_volume;
    LPDIRECTSOUND m_sound;                    // NULL until there is something to play
    LPDIRECTSOUNDBUFFER m_buffers[SOUND_COUNT]; // NULL if it couldn't be made
};

#endif // MENU_SOUNDS_H_
