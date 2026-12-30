#include "console_network.h"
#include <xtl.h>
#include <string.h>

// In the network library, but not in its header
extern "C"
{
    int __stdcall XNetLoadConfigParams(void *block);
    int __stdcall XNetSaveConfigParams(const void *block);
    int __stdcall XNetConfig(const void *block, DWORD flags);
}

struct NetBlock
{
    NetBlock()
    {
        memset(bytes, 0, sizeof(bytes));
        XNetLoadConfigParams(bytes);
    }
    unsigned char bytes[NET_BLOCK_SIZE];
};

NetSettings LoadNetSettings()
{
    const NetBlock block;
    return ReadNetSettings(block.bytes);
}

NetSettings NetSettingsInUse(const NetSettings &settings)
{
    const NetBlock block;
    return FillFromLease(settings, block.bytes);
}

bool SaveNetSettings(const NetSettings &settings)
{
    NetBlock block;
    WriteNetSettings(settings, block.bytes);
    // The library signs them: games erase settings that aren't
    XNetSaveConfigParams(block.bytes);
    const NetBlock written;
    return ReadNetSettings(written.bytes) == settings;
}

void ApplySavedNetSettings()
{
    const NetBlock block;
    XNetConfig(block.bytes, 0);
}
