#include "disk_key_warning.h"
#include "ide_device.h"
#include "translation.h"

static const int DISK_COUNT_MAX = 2;

static bool is_any_disk_locked()
{
    bool is_locked = false;
    for (int disk = 0; disk < DISK_COUNT_MAX; disk++)
    {
        IdeDevice device;
        DriveIdentity identity;
        is_locked = is_locked || (device.OpenHardDisk(disk) && device.ReadIdentity(identity) && identity.lock == LOCK_ON);
    }
    return is_locked;
}

std::string DiskKeyWarning()
{
    static const char LOCKED[] = "The hard disk key changes, and a hard disk here is LOCKED with the old one: the console can't start with it any more. Unlock "
                                 "it first with another program.";
    static const char NOT_LOCKED[] = "The hard disk key changes: a disk locked with the old one can't be used any more, and the Xbox Live accounts on the "
                                     "disk are lost.";
    return Translated(is_any_disk_locked() ? LOCKED : NOT_LOCKED);
}
