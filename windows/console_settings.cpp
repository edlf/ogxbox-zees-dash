#include "console_settings.h"
#include "drive_folders.h"
#include "kernel.h"
#include "pretend_eeprom.h"
#include <xtl.h>

static const char SECTION[] = "Console";
static const char NICKNAME[] = "Nickname";

static const ULONG SETTING_LANGUAGE = 7;
static const ULONG SETTING_VIDEO = 8;
static const ULONG SETTING_AUDIO = 9;
static const ULONG SETTING_GAME_RATING = 10;
static const ULONG SETTING_VIDEO_STANDARD = 0x103;
static const ULONG TYPE_NUMBER = 4;
static const NTSTATUS STATUS_NOT_FOUND = (NTSTATUS)0xC0000225;

static std::string settings_file()
{
    return DrivesFolder() + "\\Console.ini";
}

bool LoadConsoleSetting(const char *name, void *value, DWORD size)
{
    return GetPrivateProfileStructA(SECTION, name, value, size, settings_file().c_str()) != FALSE;
}

bool SaveConsoleSetting(const char *name, const void *value, DWORD size)
{
    return WritePrivateProfileStructA(SECTION, name, const_cast<void *>(value), size, settings_file().c_str()) != FALSE;
}

DWORD ReadConsoleNumber(ULONG setting)
{
    DWORD value = 0;
    return ReadEepromSetting(setting, &value, sizeof(value)) ? value : 0;
}

NTSTATUS __stdcall ExQueryNonVolatileSetting(ULONG setting, ULONG *type, void *value, ULONG size, ULONG *result_size)
{
    if (!ReadEepromSetting(setting, value, size))
    {
        return STATUS_NOT_FOUND;
    }
    *type = TYPE_NUMBER;
    if (result_size != NULL)
    {
        *result_size = size;
    }
    return 0;
}

NTSTATUS __stdcall ExSaveNonVolatileSetting(ULONG setting, ULONG, void *value, ULONG size)
{
    return WriteEepromSetting(setting, value, size) ? 0 : STATUS_NOT_FOUND;
}

// The one that allows every video mode
DWORD XGetAVPack()
{
    return XC_AV_PACK_HDTV;
}

DWORD XGetVideoFlags()
{
    return ReadConsoleNumber(SETTING_VIDEO) >> 16;
}

DWORD XGetVideoStandard()
{
    return (ReadConsoleNumber(SETTING_VIDEO_STANDARD) >> 8) & 0xFF;
}

DWORD XGetAudioFlags()
{
    return ReadConsoleNumber(SETTING_AUDIO);
}

DWORD XGetLanguage()
{
    return ReadConsoleNumber(SETTING_LANGUAGE);
}

DWORD XGetGameRegion()
{
    return XC_GAME_REGION_NA;
}

DWORD XGetParentalControlSetting()
{
    return ReadConsoleNumber(SETTING_GAME_RATING);
}

HANDLE XFindFirstNickname(BOOL, LPWSTR nickname, UINT size)
{
    WCHAR saved[MAX_NICKNAME];
    if (size < MAX_NICKNAME || !LoadConsoleSetting(NICKNAME, saved, sizeof(saved)))
    {
        return INVALID_HANDLE_VALUE;
    }
    memcpy(nickname, saved, sizeof(saved));
    return NULL;
}

void XFindClose(HANDLE)
{
}

BOOL XSetNickname(LPCWSTR nickname, BOOL)
{
    WCHAR saved[MAX_NICKNAME] = L"";
    wcsncpy_s(saved, nickname, _TRUNCATE);
    return SaveConsoleSetting(NICKNAME, saved, sizeof(saved));
}
