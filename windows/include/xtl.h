#ifndef XTL_H_
#define XTL_H_

// <xtl.h> of the Windows version: what the dashboard uses of the XDK, made
// from what Windows has. The names and values are the XDK's.

#include <winsock2.h>
#include <windows.h>

#include "xbox_d3d8.h"
#include "xbox_devices.h"
#include "xbox_files.h"
#include "xbox_launch.h"
#include "xbox_network.h"
#include "xbox_settings.h"

inline void *XPhysicalAlloc(SIZE_T size, ULONG_PTR, ULONG_PTR, DWORD)
{
    return VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
}

inline void XPhysicalFree(void *memory)
{
    VirtualFree(memory, 0, MEM_RELEASE);
}

#endif // XTL_H_
