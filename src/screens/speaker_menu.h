#ifndef SPEAKER_MENU_H_
#define SPEAKER_MENU_H_

#include "menu_runner.h"

// The console's own sound settings, changed in a copy: audio_flags are
// ReadConsoleAudio()'s. False once every menu closes (START).
bool RunSpeakerMenu(MenuRunner &menus, unsigned long &audio_flags);

#endif // SPEAKER_MENU_H_
