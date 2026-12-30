#include "console_audio.h"
#include "stored_settings.h"
#include <xtl.h>

unsigned long ReadConsoleAudio()
{
    return XGetAudioFlags();
}

bool SaveConsoleAudio(unsigned long flags)
{
    return SaveStoredNumber(STORED_AUDIO, flags);
}
