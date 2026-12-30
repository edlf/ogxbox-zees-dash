#include "stored_settings.h"
#include "kernel.h"

static const ULONG TYPE_NUMBER = 4;

bool ReadStoredNumber(StoredSetting setting, unsigned int &value)
{
    ULONG type;
    ULONG size;
    return ExQueryNonVolatileSetting(setting, &type, &value, sizeof(value), &size) >= 0;
}

unsigned int ReadStoredNumber(StoredSetting setting)
{
    unsigned int value = 0;
    return ReadStoredNumber(setting, value) ? value : 0;
}

bool SaveStoredNumber(StoredSetting setting, unsigned int value)
{
    return ExSaveNonVolatileSetting(setting, TYPE_NUMBER, &value, sizeof(value)) >= 0;
}
