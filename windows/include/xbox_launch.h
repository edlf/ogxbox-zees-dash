#ifndef XBOX_LAUNCH_H_
#define XBOX_LAUNCH_H_

#include <windows.h>

struct LAUNCH_DATA
{
    BYTE Data[3072];
};

struct LD_LAUNCH_DASHBOARD
{
    DWORD dwReason;
};

#define XLD_LAUNCH_DASHBOARD_MAIN_MENU 0

// Says what an Xbox would start, then starts the dashboard again like after a
// game. NULL is the console's own dashboard. Only returns if there is no such file.
DWORD XLaunchNewImage(LPCSTR path, LAUNCH_DATA *data);

#endif // XBOX_LAUNCH_H_
