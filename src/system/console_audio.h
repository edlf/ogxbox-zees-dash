#ifndef CONSOLE_AUDIO_H_
#define CONSOLE_AUDIO_H_

// The console's own sound settings, which every game uses. A change is heard when
// the next program starts.

// XC_AUDIO_FLAGS_MONO, XC_AUDIO_FLAGS_ENABLE_AC3 and so on
unsigned long ReadConsoleAudio();
// False, and nothing changed, if they can't be saved
bool SaveConsoleAudio(unsigned long flags);

#endif // CONSOLE_AUDIO_H_
