#include "eeprom_store.h"
#include "account_store.h"
#include "drives.h"
#include "eeprom_chip.h"
#include "factory_settings.h"
#include "files.h"
#include "kernel.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"
#include <string.h>

static const char READ_PROBLEM[] = "The EEPROM can't be read.";
static const char BACKUP_FOLDER[] = "EEPROM";
static const char BACKUP_EXTENSION[] = ".bin";
static const size_t FACTORY_PART_SIZE = FACTORY_SECTION_START + FACTORY_SECTION_SIZE;

static KernelCrypto g_Crypto;

static EepromKey console_key()
{
    const EepromKey key = {g_Crypto, XboxEEPROMKey};
    return key;
}

static bool read_image(EepromImage &image)
{
    unsigned char bytes[EEPROM_SIZE];
    const bool is_read = ReadEeprom(0, bytes, sizeof(bytes));
    image = is_read ? EepromImage(bytes) : EepromImage();
    return is_read;
}

// The first size bytes. What was there is put back if they can't be written.
static std::string write_image(const EepromImage &image, const EepromImage &old, size_t size)
{
    if (WriteEeprom(0, image.Bytes(), size))
    {
        return "";
    }
    return WriteEeprom(0, old.Bytes(), size) ? Translated("The EEPROM can't be written. Nothing was changed.")
                                             : Translated("The EEPROM can't be written. Don't turn the console off: restore the backup first.");
}

static std::string back_up(const EepromImage &image, std::string &path)
{
    SYSTEMTIME now;
    GetLocalTime(&now);
    const std::string time = FormatText("%04d-%02d-%02d %02d-%02d-%02d", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
    path = JoinPath(EepromBackupFolder(), time + BACKUP_EXTENSION);
    MakeFolder(LastingFolder());
    MakeFolder(EepromBackupFolder());
    const std::string content((const char *)image.Bytes(), EEPROM_SIZE);
    return WriteTextFile(path, content) ? "" : Say("The EEPROM can't be backed up: %1", DescribeFileError(GetLastError()));
}

ConsoleIdentity ReadConsoleIdentity()
{
    EepromImage image;
    if (!read_image(image))
    {
        const ConsoleIdentity unknown = {"", "", "", "", 0};
        return unknown;
    }
    return image.Identity(console_key());
}

std::string SaveConsoleIdentity(const ConsoleIdentity &identity)
{
    EepromImage old;
    if (!read_image(old) || !old.IsFactoryPartValid())
    {
        return Translated(READ_PROBLEM);
    }
    std::string backup;
    std::string problem = back_up(old, backup);
    if (!problem.empty())
    {
        return problem;
    }
    EepromImage image = old;
    image.SetIdentity(identity, console_key());
    unsigned char *const kernel_copy = FindKernelFactorySection(old.Bytes() + FACTORY_SECTION_START);
    problem = write_image(image, old, FACTORY_PART_SIZE);
    if (problem.empty() && kernel_copy != NULL)
    {
        memcpy(kernel_copy, image.Bytes() + FACTORY_SECTION_START, FACTORY_SECTION_SIZE);
    }
    return problem;
}

std::string EepromBackupFolder()
{
    return JoinPath(LastingFolder(), BACKUP_FOLDER);
}

std::string BackUpEeprom(std::string &path)
{
    EepromImage image;
    return read_image(image) ? back_up(image, path) : Translated(READ_PROBLEM);
}

static std::string read_backup(const std::string &path, EepromImage &backup)
{
    std::string content;
    EepromImage current;
    if (!ReadTextFile(path, EEPROM_SIZE, content) || content.size() != EEPROM_SIZE)
    {
        return Translated("That isn't a backup of an EEPROM: those are files of 256 bytes.");
    }
    if (!read_image(current))
    {
        return Translated(READ_PROBLEM);
    }
    backup = EepromImage((const unsigned char *)content.data());
    if (!backup.IsFactoryPartValid())
    {
        return Translated("That backup is damaged. The console wouldn't start with it.");
    }
    // Some kernels don't tell their key
    const bool has_same_keys = memcmp(backup.Bytes(), current.Bytes(), FACTORY_SECTION_START) == 0;
    if (!has_same_keys && !backup.IsEncryptedWith(console_key()))
    {
        return Translated("That backup is damaged, or from another version of the Xbox. This one wouldn't start with it.");
    }
    return "";
}

std::string CheckEepromBackup(const std::string &path)
{
    EepromImage backup;
    return read_backup(path, backup);
}

bool HasOtherHardDiskKey(const std::string &path)
{
    EepromImage backup;
    return read_backup(path, backup).empty() && backup.Identity(console_key()).hard_disk_key != ReadConsoleIdentity().hard_disk_key;
}

// After a backup. What is after the settings stays.
static std::string replace_settings(const EepromImage &image, const EepromImage &current)
{
    std::string path;
    const std::string problem = back_up(current, path);
    return problem.empty() ? write_image(image, current, EEPROM_SETTINGS_END) : problem;
}

std::string RestoreEeprom(const std::string &path)
{
    EepromImage backup;
    EepromImage current;
    const std::string problem = read_backup(path, backup);
    if (!problem.empty())
    {
        return problem;
    }
    return read_image(current) ? replace_settings(backup, current) : Translated(READ_PROBLEM);
}

std::string ResetOwnerSettings()
{
    EepromImage current;
    if (!read_image(current))
    {
        return Translated(READ_PROBLEM);
    }
    EepromImage image = current;
    image.ResetOwnerSettings();
    return replace_settings(image, current);
}
