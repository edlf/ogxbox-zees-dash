#include "dashboard_process.h"
#include "dashboard_window.h"
#include "drive_folders.h"
#include "kernel.h"
#include <xtl.h>

void EndDashboard()
{
    ExitProcess(0);
}

void RestartDashboard()
{
    char program[MAX_PATH] = "";
    GetModuleFileNameA(NULL, program, sizeof(program));
    STARTUPINFOA startup = {sizeof(startup)};
    PROCESS_INFORMATION process;
    if (CreateProcessA(program, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process))
    {
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    ExitProcess(0);
}

static bool is_dashboard(const std::string &device_path)
{
    return _stricmp(device_path.c_str(), std::string(XeImageFileName.Buffer, XeImageFileName.Length).c_str()) == 0;
}

DWORD XLaunchNewImage(LPCSTR path, LAUNCH_DATA *)
{
    const std::string device_path = (path == NULL) ? "" : DevicePathOf(path);
    const std::string pc_path = PcPathOfDevice(device_path);
    if (path != NULL && !IsPcFile(pc_path))
    {
        return ERROR_FILE_NOT_FOUND;
    }
    if (!is_dashboard(device_path))
    {
        const std::string started = (path == NULL) ? "its own dashboard" : pc_path;
        TellInWindow("An Xbox would start " + started + " now.\n\nZee's Dash starts again, like when you come back from it.");
    }
    RestartDashboard();
    return ERROR_SUCCESS;
}
