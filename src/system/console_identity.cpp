#include "console_identity.h"
#include "kernel.h"
#include "text_utils.h"

static const UCHAR SMC_ADDRESS = 0x20;
static const UCHAR SMC_VERSION = 0x01;
static const int SMC_VERSION_LENGTH = 3;

static const UCHAR CONEXANT_ADDRESS = 0x8A;
static const UCHAR FOCUS_ADDRESS = 0xD4;
static const UCHAR XCALIBUR_ADDRESS = 0xE0;

// The kernel's number for what the EEPROM has
static const ULONG SETTING_SERIAL_NUMBER = 0x100;
static const int SERIAL_NUMBER_LENGTH = 12;

std::string ReadSmcVersion()
{
    // The next read gives its first character
    HalWriteSMBusValue(SMC_ADDRESS, SMC_VERSION, FALSE, 0);
    std::string version;
    for (int i = 0; i < SMC_VERSION_LENGTH; i++)
    {
        ULONG character = 0;
        if (HalReadSMBusValue(SMC_ADDRESS, SMC_VERSION, FALSE, &character) < 0)
        {
            return "";
        }
        version += (char)character;
    }
    return version;
}

static bool answers(UCHAR address)
{
    ULONG value = 0;
    return HalReadSMBusValue(address, 0, FALSE, &value) >= 0;
}

VideoChip ReadVideoChip()
{
    return answers(CONEXANT_ADDRESS)   ? VIDEO_CHIP_CONEXANT
           : answers(FOCUS_ADDRESS)    ? VIDEO_CHIP_FOCUS
           : answers(XCALIBUR_ADDRESS) ? VIDEO_CHIP_XCALIBUR
                                       : VIDEO_CHIP_UNKNOWN;
}

std::string ReadSerialNumber()
{
    char serial[SERIAL_NUMBER_LENGTH] = {0};
    ULONG type;
    if (ExQueryNonVolatileSetting(SETTING_SERIAL_NUMBER, &type, serial, sizeof(serial), NULL) < 0)
    {
        return "";
    }
    return std::string(serial, sizeof(serial));
}

std::string ReadHardDiskKey()
{
    std::string key;
    for (int i = 0; i < sizeof(XboxHDKey); i++)
    {
        key += FormatText("%02X", XboxHDKey[i]);
    }
    return key;
}
