#ifndef SMC_H_
#define SMC_H_

// The system management controller: temperatures, fan, light, DVD tray and power

#include "front_light.h"

enum TrayState
{
    TRAY_OPEN,
    TRAY_EMPTY,
    TRAY_HAS_DISC,
    TRAY_BUSY
};

// Celsius, 0 if it can't be read
int ReadCpuTemperature();
int ReadBoardTemperature();
int ReadFanPercent();
// The light around the eject button. Automatic gives it back to the SMC.
void SetLed(LedColor color);

TrayState ReadTrayState();
// Without this the SMC resets the console when the tray opens. It forgets
// whenever the tray moves, so call it again then.
void KeepRunningOnEject();
void OpenTray();
void CloseTray();

// These don't return
void RebootConsole();
void PowerCycleConsole();
void ShutDownConsole();

#endif // SMC_H_
