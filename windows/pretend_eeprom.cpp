#include "pretend_eeprom.h"
#include "account_store.h"
#include "drive_folders.h"
#include "eeprom_image.h"
#include "factory_settings.h"
#include "kernel.h"
#include <xtl.h>
#include <bcrypt.h>
#include <stdio.h>

#pragma comment(lib, "bcrypt.lib")

// Of the kernel
extern const UCHAR XboxEEPROMKey[16] = {0};

struct SettingPlace
{
    ULONG setting;
    size_t start;
    size_t size;
};

static const SettingPlace g_Places[] = {
    {0, 0x64, 4},   {1, 0x68, 4},   {2, 0x78, 4},   {3, 0x88, 4},   {4, 0x6C, 4},   {5, 0x7C, 4},   {6, 0x8C, 4},
    {7, 0x90, 4},   {8, 0x94, 4},   {9, 0x98, 4},   {10, 0x9C, 4},  {11, 0xA0, 4},  {12, 0xA4, 4},  {13, 0xA8, 4},
    {14, 0xAC, 4},  {15, 0xB0, 4},  {16, 0xB4, 4},  {17, 0xB8, 4},  {18, 0xBC, 4},  {0x100, 0x34, 12}, {0x103, 0x58, 4}};
static const ULONG SETTING_LANGUAGE = 7;
static const ULONG SETTING_VIDEO = 8;
static const unsigned int NTSC_M = 0x00400100;

static unsigned char g_Bytes[EEPROM_SIZE];

void __stdcall XcHMAC(const UCHAR *key, ULONG key_size, const UCHAR *data, ULONG size, const UCHAR *, ULONG, UCHAR *digest)
{
    BCryptHash(BCRYPT_HMAC_SHA1_ALG_HANDLE, const_cast<UCHAR *>(key), key_size, const_cast<UCHAR *>(data), size, digest, HASH_SIZE);
}

static std::string eeprom_file()
{
    return DrivesFolder() + "\\EEPROM.bin";
}

static void save()
{
    FILE *file = NULL;
    if (fopen_s(&file, eeprom_file().c_str(), "wb") == 0)
    {
        fwrite(g_Bytes, 1, sizeof(g_Bytes), file);
        fclose(file);
    }
}

static EepromImage make_image()
{
    KernelCrypto crypto;
    const EepromKey key = {crypto, XboxEEPROMKey};
    const ConsoleIdentity identity = {"116356214109", "0050F2010203", std::string(CONSOLE_KEY_LENGTH, '5'), std::string(CONSOLE_KEY_LENGTH, '0'), XC_GAME_REGION_NA};
    return EepromImage(identity, key);
}

static bool write_number(ULONG setting, DWORD value)
{
    return WriteEepromSetting(setting, &value, sizeof(value));
}

// From the file, or new
static void load()
{
    static bool is_loaded = false;
    if (is_loaded)
    {
        return;
    }
    is_loaded = true;
    FILE *file = NULL;
    if (fopen_s(&file, eeprom_file().c_str(), "rb") == 0)
    {
        const bool is_whole = fread(g_Bytes, 1, sizeof(g_Bytes), file) == sizeof(g_Bytes);
        fclose(file);
        if (is_whole)
        {
            return;
        }
    }
    memcpy(g_Bytes, make_image().Bytes(), sizeof(g_Bytes));
    SetFactoryVideo(g_Bytes + FACTORY_SECTION_START, NTSC_M);
    write_number(SETTING_LANGUAGE, XC_LANGUAGE_ENGLISH);
    write_number(SETTING_VIDEO, (XC_VIDEO_FLAGS_HDTV_480p | XC_VIDEO_FLAGS_HDTV_720p) << 16);
}

static const SettingPlace *find_place(ULONG setting, ULONG size)
{
    for (const SettingPlace &place : g_Places)
    {
        if (place.setting == setting && place.size <= size)
        {
            return &place;
        }
    }
    return NULL;
}

USHORT ReadEepromWord(UCHAR at)
{
    load();
    return (USHORT)(g_Bytes[at] | (g_Bytes[at + 1] << 8));
}

void WriteEepromWord(UCHAR at, USHORT word)
{
    load();
    g_Bytes[at] = (unsigned char)word;
    g_Bytes[at + 1] = (unsigned char)(word >> 8);
    save();
}

bool ReadEepromSetting(ULONG setting, void *value, ULONG size)
{
    load();
    const SettingPlace *place = find_place(setting, size);
    if (place != NULL)
    {
        memcpy(value, g_Bytes + place->start, place->size);
    }
    return place != NULL;
}

bool WriteEepromSetting(ULONG setting, const void *value, ULONG size)
{
    load();
    const SettingPlace *place = find_place(setting, size);
    if (place != NULL)
    {
        memcpy(g_Bytes + place->start, value, place->size);
        UpdateFactoryChecksum(g_Bytes + FACTORY_SECTION_START);
        save();
    }
    return place != NULL;
}
