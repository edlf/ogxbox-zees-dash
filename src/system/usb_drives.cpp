#include "usb_drives.h"
#include "file_names.h"
#include "usb_stick.h"
#include <stdlib.h>
extern "C"
{
#include "ff.h"
#include "diskio.h"
}

struct UsbDrive
{
    UsbStick stick;
    FATFS volume;
    bool is_mounted;
    volatile LONG is_taken; // By what mounts, reads or formats a device
};
static UsbDrive g_UsbDrives[USB_DRIVE_COUNT];

struct UsbFile
{
    FIL file;
};

// -1 if the letter isn't a USB drive's
static int drive_index(char letter)
{
    const char upper = (letter >= 'a' && letter <= 'z') ? (char)(letter - 'a' + 'A') : letter;
    return (upper >= FIRST_USB_LETTER && upper < FIRST_USB_LETTER + USB_DRIVE_COUNT) ? upper - FIRST_USB_LETTER : -1;
}

// "P:\Games\x" is FatFs's "0:/Games/x", in UTF-8
static std::string fat_path(const std::string &path)
{
    std::string converted = std::string(1, (char)('0' + drive_index(path[0]))) + ":" + NameToUtf8(path.substr(2));
    for (size_t i = 0; i < converted.size(); i++)
    {
        converted[i] = (converted[i] == '\\') ? '/' : converted[i];
    }
    return converted;
}

static bool succeeded(FRESULT result)
{
    static const struct
    {
        FRESULT result;
        DWORD error;
    } errors[] = {
        {FR_DISK_ERR, ERROR_IO_DEVICE},
        {FR_INT_ERR, ERROR_DISK_CORRUPT},
        {FR_NOT_READY, ERROR_DEVICE_NOT_CONNECTED},
        {FR_NO_FILE, ERROR_FILE_NOT_FOUND},
        {FR_NO_PATH, ERROR_PATH_NOT_FOUND},
        {FR_INVALID_NAME, ERROR_INVALID_NAME},
        {FR_DENIED, ERROR_ACCESS_DENIED},
        {FR_EXIST, ERROR_ALREADY_EXISTS},
        {FR_INVALID_OBJECT, ERROR_DEVICE_NOT_CONNECTED},
        {FR_WRITE_PROTECTED, ERROR_WRITE_PROTECT},
        {FR_NOT_ENABLED, ERROR_DEVICE_NOT_CONNECTED},
        {FR_NO_FILESYSTEM, ERROR_UNRECOGNIZED_VOLUME},
        {FR_LOCKED, ERROR_SHARING_VIOLATION},
        {FR_TOO_MANY_OPEN_FILES, ERROR_TOO_MANY_OPEN_FILES},
        {FR_MKFS_ABORTED, ERROR_NOT_SUPPORTED},
    };
    if (result == FR_OK)
    {
        return true;
    }
    DWORD error = ERROR_GEN_FAILURE;
    for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++)
    {
        error = (errors[i].result == result) ? errors[i].error : error;
    }
    SetLastError(error);
    return false;
}

// Same, but a device that was pulled out says so
static bool succeeded_on(int drive, FRESULT result)
{
    const bool ok = succeeded(result);
    const UsbStick &stick = g_UsbDrives[drive].stick;
    if (result == FR_DISK_ERR && (!stick.IsPresent() || stick.HasLostMedium()))
    {
        SetLastError(ERROR_DEVICE_NOT_CONNECTED);
    }
    return ok;
}

static bool succeeded_on(const std::string &path, FRESULT result)
{
    return succeeded_on(drive_index(path[0]), result);
}

// What FatFs calls

struct VolumeLocks
{
    VolumeLocks()
    {
        for (int i = 0; i <= FF_VOLUMES; i++)
        {
            InitializeCriticalSection(&sections[i]);
        }
    }
    CRITICAL_SECTION sections[FF_VOLUMES + 1]; // The last is for all of them
};
static VolumeLocks g_Locks;

extern "C" int ff_mutex_create(int)
{
    return 1; // They are never deleted, so a thread can still be waiting when a drive goes
}

extern "C" void ff_mutex_delete(int)
{
}

extern "C" int ff_mutex_take(int volume)
{
    EnterCriticalSection(&g_Locks.sections[volume]);
    return 1;
}

extern "C" void ff_mutex_give(int volume)
{
    LeaveCriticalSection(&g_Locks.sections[volume]);
}

extern "C" void *ff_memalloc(UINT size)
{
    return malloc(size);
}

extern "C" void ff_memfree(void *block)
{
    free(block);
}

// Local time, like on a PC
extern "C" DWORD get_fattime()
{
    SYSTEMTIME now;
    GetLocalTime(&now);
    if (now.wYear < 1980)
    {
        return (1 << 21) | (1 << 16);
    }
    return ((DWORD)(now.wYear - 1980) << 25) | ((DWORD)now.wMonth << 21) | ((DWORD)now.wDay << 16) | ((DWORD)now.wHour << 11) | ((DWORD)now.wMinute << 5) |
           (now.wSecond / 2);
}

extern "C" DSTATUS disk_status(BYTE drive)
{
    const UsbStick &stick = g_UsbDrives[drive].stick;
    const bool is_there = stick.IsPresent() && !stick.HasLostMedium();
    return (DSTATUS)((is_there ? 0 : (STA_NOINIT | STA_NODISK)) | (stick.IsWriteProtected() ? STA_PROTECT : 0));
}

// It's started before it's mounted
extern "C" DSTATUS disk_initialize(BYTE drive)
{
    return disk_status(drive);
}

extern "C" DRESULT disk_read(BYTE drive, BYTE *data, LBA_t sector, UINT count)
{
    return g_UsbDrives[drive].stick.Read(sector, count, data) ? RES_OK : RES_ERROR;
}

extern "C" DRESULT disk_write(BYTE drive, const BYTE *data, LBA_t sector, UINT count)
{
    UsbStick &stick = g_UsbDrives[drive].stick;
    return stick.Write(sector, count, data) ? RES_OK : stick.IsWriteProtected() ? RES_WRPRT : RES_ERROR;
}

extern "C" DRESULT disk_ioctl(BYTE drive, BYTE command, void *data)
{
    UsbStick &stick = g_UsbDrives[drive].stick;
    switch (command)
    {
    case CTRL_SYNC:
        return stick.Flush() ? RES_OK : RES_ERROR;
    case GET_SECTOR_COUNT:
        *(LBA_t *)data = stick.SectorCount();
        return RES_OK;
    case GET_SECTOR_SIZE:
        *(WORD *)data = (WORD)stick.SectorSize();
        return RES_OK;
    case GET_BLOCK_SIZE:
        *(DWORD *)data = 1; // In sectors, when it isn't known
        return RES_OK;
    default:
        return RES_PARERR;
    }
}

// Mounting

static std::string volume_name(int drive)
{
    return std::string(1, (char)('0' + drive)) + ":";
}

// One of the drives that nothing else has, until it's gone. Several can be started
// at a time.
class FreeDrive
{
  public:
    FreeDrive(int port, int slot) : m_index(0), m_state(UsbStick::UNUSABLE)
    {
        while (m_index < USB_DRIVE_COUNT && InterlockedExchange((LPLONG)&g_UsbDrives[m_index].is_taken, 1) != 0)
        {
            m_index++;
        }
        if (m_index < USB_DRIVE_COUNT)
        {
            g_UsbDrives[m_index].stick.Attach(port, slot);
            m_state = g_UsbDrives[m_index].stick.Start();
        }
    }
    ~FreeDrive()
    {
        if (m_index < USB_DRIVE_COUNT && !g_UsbDrives[m_index].is_mounted)
        {
            g_UsbDrives[m_index].is_taken = 0;
        }
    }
    int Index() const
    {
        return m_index;
    }
    UsbStick::State State() const
    {
        return m_state;
    }

  private:
    FreeDrive(const FreeDrive &);
    FreeDrive &operator=(const FreeDrive &);

    int m_index;
    UsbStick::State m_state;
};

unsigned long long ReadUsbDeviceBytes(int port, int slot)
{
    const FreeDrive drive(port, slot);
    if (drive.State() != UsbStick::READY)
    {
        return 0;
    }
    const UsbStick &stick = g_UsbDrives[drive.Index()].stick;
    return stick.SectorCount() * stick.SectorSize();
}

bool FormatUsbDrive(int port, int slot, UsbFormat format)
{
    const UINT work_size = 64 * 1024;
    const FreeDrive drive(port, slot);
    if (drive.State() != UsbStick::READY)
    {
        SetLastError(ERROR_NOT_READY);
        return false;
    }
    std::vector<BYTE> work(work_size);
    MKFS_PARM parameters;
    memset(&parameters, 0, sizeof(parameters));
    parameters.fmt = (BYTE)(format == USB_FORMAT_EXFAT ? FM_EXFAT : FM_FAT32);
    parameters.n_fat = (BYTE)(format == USB_FORMAT_EXFAT ? 1 : 2);
    return succeeded_on(drive.Index(), f_mkfs(volume_name(drive.Index()).c_str(), &parameters, &work[0], work_size));
}

UsbMountResult MountUsbDrive(int port, int slot, char &letter)
{
    const FreeDrive drive(port, slot);
    if (drive.State() != UsbStick::READY)
    {
        return (drive.State() == UsbStick::STARTING) ? USB_STARTING : USB_UNREADABLE;
    }
    UsbDrive &usb = g_UsbDrives[drive.Index()];
    const std::string name = volume_name(drive.Index());
    if (f_mount(&usb.volume, name.c_str(), 1) != FR_OK)
    {
        f_mount(NULL, name.c_str(), 0);
        return USB_UNREADABLE;
    }
    usb.is_mounted = true;
    letter = (char)(FIRST_USB_LETTER + drive.Index());
    return USB_MOUNTED;
}

void UnmountUsbDrive(char letter)
{
    const int drive = drive_index(letter);
    if (drive < 0 || !g_UsbDrives[drive].is_mounted)
    {
        return;
    }
    // Not in the middle of another thread's file
    ff_mutex_take(drive);
    f_mount(NULL, volume_name(drive).c_str(), 0);
    g_UsbDrives[drive].is_mounted = false;
    g_UsbDrives[drive].is_taken = 0;
    ff_mutex_give(drive);
}

bool HasUsbDriveLostMedium(char letter)
{
    const int drive = drive_index(letter);
    return drive >= 0 && g_UsbDrives[drive].is_mounted && g_UsbDrives[drive].stick.HasLostMedium();
}

std::string UsbDriveLabel(char letter)
{
    char label[34 * 3] = "";
    bool exact;
    const int drive = drive_index(letter);
    if (drive < 0 || f_getlabel(volume_name(drive).c_str(), label, NULL) != FR_OK)
    {
        return "";
    }
    return Utf8ToLatin1(label, exact);
}

static unsigned int cluster_bytes(const FATFS &volume)
{
    return (unsigned int)volume.csize * volume.ssize;
}

DriveRoom ReadUsbDriveRoom(char letter)
{
    DriveRoom room = {0, 0, 0, false};
    const int drive = drive_index(letter);
    if (drive < 0 || !g_UsbDrives[drive].is_mounted)
    {
        return room;
    }
    const FATFS &volume = g_UsbDrives[drive].volume;
    const DWORD clusters = volume.n_fatent - 2;
    room.cluster_bytes = cluster_bytes(volume);
    room.total = (unsigned long long)clusters * room.cluster_bytes;
    // exFAT's bitmap is small enough to count
    if (volume.free_clst > clusters && volume.fs_type != FS_EXFAT)
    {
        return room;
    }
    DWORD free_clusters = 0;
    FATFS *found = NULL;
    room.is_free_known = f_getfree(volume_name(drive).c_str(), &free_clusters, &found) == FR_OK;
    room.free = (unsigned long long)free_clusters * room.cluster_bytes;
    return room;
}

bool UsbDriveHoldsLargeFiles(char letter)
{
    const int drive = drive_index(letter);
    return drive >= 0 && g_UsbDrives[drive].volume.fs_type == FS_EXFAT;
}

// Folders and names

static FILETIME from_fat_time(WORD date, WORD time)
{
    SYSTEMTIME parts;
    memset(&parts, 0, sizeof(parts));
    parts.wYear = (WORD)(1980 + (date >> 9));
    parts.wMonth = (WORD)((date >> 5) & 15);
    parts.wDay = (WORD)(date & 31);
    parts.wHour = (WORD)(time >> 11);
    parts.wMinute = (WORD)((time >> 5) & 63);
    parts.wSecond = (WORD)((time & 31) * 2);
    FILETIME local = {0, 0};
    FILETIME utc = {0, 0};
    if (SystemTimeToFileTime(&parts, &local))
    {
        LocalFileTimeToFileTime(&local, &utc);
    }
    return utc;
}

static FileEntry to_entry(const FILINFO &info)
{
    FileEntry entry;
    entry.name = NameFromUtf8(info.fname);
    entry.is_folder = (info.fattrib & AM_DIR) != 0;
    entry.size = info.fsize;
    entry.modified = from_fat_time(info.fdate, info.ftime);
    return entry;
}

bool ListUsbFolder(const std::string &folder, std::vector<FileEntry> &entries)
{
    DIR search;
    if (!succeeded_on(folder, f_opendir(&search, fat_path(folder).c_str())))
    {
        return false;
    }
    FILINFO info;
    FRESULT result = f_readdir(&search, &info);
    while (result == FR_OK && info.fname[0] != '\0')
    {
        entries.push_back(to_entry(info));
        result = f_readdir(&search, &info);
    }
    f_closedir(&search);
    return succeeded_on(folder, result);
}

bool FindUsbItem(const std::string &path, FileEntry &entry)
{
    // FatFs has no entry for the root
    if (path.size() <= 3)
    {
        const FileEntry root = {"", true, 0, {0, 0}};
        entry = root;
        const bool is_mounted = g_UsbDrives[drive_index(path[0])].is_mounted;
        SetLastError(is_mounted ? NO_ERROR : ERROR_PATH_NOT_FOUND);
        return is_mounted;
    }
    FILINFO info;
    if (!succeeded_on(path, f_stat(fat_path(path).c_str(), &info)))
    {
        return false;
    }
    entry = to_entry(info);
    return true;
}

bool MakeUsbFolder(const std::string &path)
{
    return succeeded_on(path, f_mkdir(fat_path(path).c_str()));
}

bool RemoveUsbItem(const std::string &path)
{
    FileEntry entry;
    if (!FindUsbItem(path, entry))
    {
        return false;
    }
    const FRESULT result = f_unlink(fat_path(path).c_str());
    if (result == FR_DENIED && entry.is_folder)
    {
        SetLastError(ERROR_DIR_NOT_EMPTY);
        return false;
    }
    return succeeded_on(path, result);
}

bool RenameUsbItem(const std::string &from, const std::string &to)
{
    return succeeded_on(from, f_rename(fat_path(from).c_str(), fat_path(to).c_str()));
}

bool MakeUsbItemWritable(const std::string &path)
{
    return f_chmod(fat_path(path).c_str(), 0, AM_RDO) == FR_OK;
}

void SetUsbItemTime(const std::string &path, const FILETIME &modified)
{
    FILETIME local;
    SYSTEMTIME parts;
    if (!FileTimeToLocalFileTime(&modified, &local) || !FileTimeToSystemTime(&local, &parts) || parts.wYear < 1980)
    {
        return;
    }
    FILINFO info;
    memset(&info, 0, sizeof(info));
    info.fdate = (WORD)(((parts.wYear - 1980) << 9) | (parts.wMonth << 5) | parts.wDay);
    info.ftime = (WORD)((parts.wHour << 11) | (parts.wMinute << 5) | (parts.wSecond / 2));
    f_utime(fat_path(path).c_str(), &info);
}

// Files

UsbFile *OpenUsbFile(const std::string &path, UsbOpenMode mode)
{
    const BYTE access = (mode == USB_OPEN_READ) ? FA_READ : (mode == USB_OPEN_NEW) ? (FA_WRITE | FA_CREATE_ALWAYS) : (FA_WRITE | FA_OPEN_ALWAYS);
    UsbFile *file = new UsbFile;
    if (!succeeded_on(path, f_open(&file->file, fat_path(path).c_str(), access)))
    {
        const DWORD error = GetLastError();
        delete file;
        SetLastError(error);
        return NULL;
    }
    return file;
}

static int drive_of(const UsbFile *file)
{
    return file->file.obj.fs->pdrv;
}

bool ReadUsbFile(UsbFile *file, void *data, DWORD size, DWORD &read)
{
    UINT count = 0;
    const bool ok = succeeded_on(drive_of(file), f_read(&file->file, data, size, &count));
    read = count;
    return ok;
}

bool WriteUsbFile(UsbFile *file, const void *data, DWORD size)
{
    UINT count = 0;
    if (!succeeded_on(drive_of(file), f_write(&file->file, data, size, &count)))
    {
        return false;
    }
    if (count != size)
    {
        // FAT32 stops there too
        SetLastError(ERROR_DISK_FULL);
        return false;
    }
    return true;
}

bool SeekUsbFile(UsbFile *file, unsigned long long offset)
{
    return succeeded_on(drive_of(file), f_lseek(&file->file, offset));
}

unsigned long long UsbFileSize(const UsbFile *file)
{
    return f_size(&file->file);
}

bool TruncateUsbFile(UsbFile *file)
{
    return succeeded_on(drive_of(file), f_truncate(&file->file));
}

bool CloseUsbFile(UsbFile *file)
{
    // Closing forgets the drive
    const int drive = drive_of(file);
    const bool ok = succeeded_on(drive, f_close(&file->file));
    delete file;
    return ok;
}
