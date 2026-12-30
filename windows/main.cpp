#include "app.h"
#include "drive_folders.h"
#include <objbase.h>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    // Otherwise Windows would make the picture larger, and blurred
    SetProcessDPIAware();
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    MakeDriveFolders();

    static App app;
    app.Run();
    return 0;
}
