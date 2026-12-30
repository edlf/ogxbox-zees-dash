#include "data_disc.h"
#include "disc_drive.h"
#include "iso_volume.h"
#include "path_utils.h"
#include "smc.h"
#include "udf_volume.h"

static const unsigned int CHUNK_SECTORS = 16; // Read at a time
static const DWORD CHUNK_SIZE = CHUNK_SECTORS * DISC_SECTOR_SIZE;

class CriticalSection
{
  public:
    CriticalSection()
    {
        InitializeCriticalSection(&m_section);
    }
    CRITICAL_SECTION *Get()
    {
        return &m_section;
    }

  private:
    CRITICAL_SECTION m_section;
};

class Lock
{
  public:
    explicit Lock(CriticalSection &section) : m_section(section)
    {
        EnterCriticalSection(m_section.Get());
    }
    ~Lock()
    {
        LeaveCriticalSection(m_section.Get());
    }

  private:
    CriticalSection &m_section;
};

struct DiscChunk
{
    unsigned int start;
    unsigned int count; // 0 if there is nothing in it
    unsigned int last_use;
    unsigned char data[CHUNK_SIZE];
};

// Reads the disc, keeping what was read last: a path's folders are read for each
// of its files, and the drive needs long to go back to them
class CachedDisc : public SectorReader
{
  public:
    CachedDisc() : m_uses(0)
    {
        Forget();
    }
    bool Open()
    {
        Forget();
        return m_drive.Open();
    }
    bool ReadSector(unsigned int sector, unsigned char *data)
    {
        DiscChunk *chunk = Find(sector);
        if (chunk == NULL)
        {
            chunk = &Oldest();
            Fill(*chunk, sector);
        }
        if (chunk->count == 0)
        {
            return false;
        }
        chunk->last_use = ++m_uses;
        memcpy(data, chunk->data + (sector - chunk->start) * DISC_SECTOR_SIZE, DISC_SECTOR_SIZE);
        return true;
    }
    unsigned int SectorCount()
    {
        return m_drive.SectorCount();
    }
    bool ReadChunk(unsigned int first, void *data)
    {
        return m_drive.ReadSectors(first, CHUNK_SECTORS, data);
    }

  private:
    static const int CHUNKS_KEPT = 8;

    void Forget()
    {
        for (int i = 0; i < CHUNKS_KEPT; i++)
        {
            m_chunks[i].count = 0;
            m_chunks[i].last_use = 0;
        }
    }
    DiscChunk *Find(unsigned int sector)
    {
        for (int i = 0; i < CHUNKS_KEPT; i++)
        {
            if (sector >= m_chunks[i].start && sector - m_chunks[i].start < m_chunks[i].count)
            {
                return &m_chunks[i];
            }
        }
        return NULL;
    }
    DiscChunk &Oldest()
    {
        int oldest = 0;
        for (int i = 1; i < CHUNKS_KEPT; i++)
        {
            oldest = (m_chunks[i].last_use < m_chunks[oldest].last_use) ? i : oldest;
        }
        return m_chunks[oldest];
    }
    // Only the sector itself if the disc ends too soon after it
    void Fill(DiscChunk &chunk, unsigned int sector)
    {
        chunk.start = sector - sector % CHUNK_SECTORS;
        chunk.count = m_drive.ReadSectors(chunk.start, CHUNK_SECTORS, chunk.data) ? CHUNK_SECTORS : 0;
        if (chunk.count == 0)
        {
            chunk.start = sector;
            chunk.count = m_drive.ReadSectors(sector, 1, chunk.data) ? 1 : 0;
        }
    }

    DiscDrive m_drive;
    DiscChunk m_chunks[CHUNKS_KEPT];
    unsigned int m_uses;
};

enum DiscState
{
    DISC_NOT_LOOKED_AT,
    DISC_NOT_OURS, // The kernel's, or no files at all
    DISC_MOUNTED
};

struct DataDiscFile
{
    unsigned int disc; // g_DiscNumber when it was opened
    std::vector<DiscRun> runs;
    unsigned long long size;
    unsigned long long position;
    size_t run; // The one that was read last, and where it starts in the file
    unsigned long long run_start;
};

static CriticalSection g_DiscLock; // For all of these
static CachedDisc g_Disc;
static IsoVolume g_IsoVolume(g_Disc);
static UdfVolume g_UdfVolume(g_Disc);
static DiscVolume *g_Volume = &g_IsoVolume;
static DiscState g_DiscState = DISC_NOT_LOOKED_AT;
static unsigned int g_DiscNumber = 0;

static bool does_kernel_read_it()
{
    WIN32_FIND_DATA found;
    HANDLE search = FindFirstFile("D:\\*", &found);
    if (search != INVALID_HANDLE_VALUE)
    {
        FindClose(search);
        return true;
    }
    return GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_NO_MORE_FILES;
}

// Many discs have both formats, and UDF has the longer names and larger files
static bool open_volume()
{
    g_Volume = &g_UdfVolume;
    if (!g_Volume->Open())
    {
        g_Volume = &g_IsoVolume;
        return g_Volume->Open();
    }
    return true;
}

bool IsOnDataDisc(const std::string &path)
{
    if (!IsAbsolutePath(path) || (path[0] != 'D' && path[0] != 'd'))
    {
        return false;
    }
    Lock lock(g_DiscLock);
    if (g_DiscState == DISC_NOT_LOOKED_AT && ReadTrayState() == TRAY_HAS_DISC)
    {
        g_DiscState = (!does_kernel_read_it() && g_Disc.Open() && open_volume()) ? DISC_MOUNTED : DISC_NOT_OURS;
    }
    return g_DiscState == DISC_MOUNTED;
}

void ForgetDataDisc()
{
    Lock lock(g_DiscLock);
    g_DiscState = DISC_NOT_LOOKED_AT;
    g_DiscNumber++;
}

static FILETIME to_file_time(const DiscTime &time)
{
    static const long long UNITS_PER_MINUTE = 60 * 10000000LL;
    SYSTEMTIME parts;
    FILETIME result = {0, 0};
    memset(&parts, 0, sizeof(parts));
    parts.wYear = (WORD)time.year;
    parts.wMonth = (WORD)time.month;
    parts.wDay = (WORD)time.day;
    parts.wHour = (WORD)time.hour;
    parts.wMinute = (WORD)time.minute;
    parts.wSecond = (WORD)time.second;
    if (SystemTimeToFileTime(&parts, &result))
    {
        ULARGE_INTEGER units;
        units.LowPart = result.dwLowDateTime;
        units.HighPart = result.dwHighDateTime;
        units.QuadPart -= time.minutes_east * UNITS_PER_MINUTE;
        result.dwLowDateTime = units.LowPart;
        result.dwHighDateTime = units.HighPart;
    }
    return result;
}

static FileEntry to_entry(const DiscItem &item)
{
    const FileEntry entry = {item.name, item.is_folder, item.size, to_file_time(item.modified)};
    return entry;
}

static bool find_item(const std::string &path, DiscItem &item)
{
    const bool found = g_DiscState == DISC_MOUNTED && g_Volume->Find(path.substr(2), item);
    SetLastError(found ? NO_ERROR : ERROR_FILE_NOT_FOUND);
    return found;
}

bool ListDataDiscFolder(const std::string &folder, std::vector<FileEntry> &entries)
{
    Lock lock(g_DiscLock);
    std::vector<DiscItem> items;
    if (g_DiscState != DISC_MOUNTED || !g_Volume->List(folder.substr(2), items))
    {
        SetLastError(ERROR_IO_DEVICE);
        return false;
    }
    for (size_t i = 0; i < items.size(); i++)
    {
        entries.push_back(to_entry(items[i]));
    }
    return true;
}

bool FindDataDiscItem(const std::string &path, FileEntry &entry)
{
    Lock lock(g_DiscLock);
    DiscItem item;
    if (!find_item(path, item))
    {
        return false;
    }
    entry = to_entry(item);
    return true;
}

DataDiscFile *OpenDataDiscFile(const std::string &path)
{
    Lock lock(g_DiscLock);
    DiscItem item;
    if (!find_item(path, item) || item.is_folder)
    {
        return NULL;
    }
    std::vector<DiscRun> runs;
    if (!g_Volume->FindRuns(item, runs))
    {
        SetLastError(ERROR_IO_DEVICE);
        return NULL;
    }
    DataDiscFile *file = new DataDiscFile;
    file->disc = g_DiscNumber;
    file->runs = runs;
    file->size = item.size;
    file->position = 0;
    file->run = 0;
    file->run_start = 0;
    return file;
}

// Where the file's position is: false if the disc doesn't say
static bool find_run(DataDiscFile *file)
{
    if (file->position < file->run_start)
    {
        file->run = 0;
        file->run_start = 0;
    }
    while (file->run < file->runs.size() && file->position - file->run_start >= file->runs[file->run].size)
    {
        file->run_start += file->runs[file->run].size;
        file->run++;
    }
    return file->run < file->runs.size();
}

// Up to size bytes of one run, and at most a chunk. 0 if it failed.
static DWORD read_part(DataDiscFile *file, unsigned char *target, DWORD size)
{
    if (!find_run(file))
    {
        return 0;
    }
    const DiscRun &run = file->runs[file->run];
    const unsigned long long offset = file->position - file->run_start;
    const unsigned long long left = run.size - offset;
    const DWORD wanted = (left < size) ? (DWORD)left : size;
    if (run.is_empty)
    {
        memset(target, 0, wanted);
        return wanted;
    }
    const unsigned int sector = run.first_sector + (unsigned int)((run.first_byte + offset) / DISC_SECTOR_SIZE);
    const DWORD skipped = (DWORD)((run.first_byte + offset) % DISC_SECTOR_SIZE);
    // The drive only fills aligned memory
    const bool is_aligned = ((DWORD)target & 3) == 0;
    if (is_aligned && skipped == 0 && wanted >= CHUNK_SIZE)
    {
        return g_Disc.ReadChunk(sector, target) ? CHUNK_SIZE : 0;
    }
    unsigned char bytes[DISC_SECTOR_SIZE];
    const DWORD part = min(DISC_SECTOR_SIZE - skipped, wanted);
    if (!g_Disc.ReadSector(sector, bytes))
    {
        return 0;
    }
    memcpy(target, bytes + skipped, part);
    return part;
}

bool ReadDataDiscFile(DataDiscFile *file, void *data, DWORD size, DWORD &read)
{
    unsigned char *target = (unsigned char *)data;
    read = 0;
    while (read < size && file->position < file->size)
    {
        // Between two chunks others can read too
        Lock lock(g_DiscLock);
        if (g_DiscState != DISC_MOUNTED || g_DiscNumber != file->disc)
        {
            SetLastError(ERROR_NOT_READY);
            return false;
        }
        const DWORD part = read_part(file, target + read, size - read);
        if (part == 0)
        {
            SetLastError(ERROR_IO_DEVICE);
            return false;
        }
        read += part;
        file->position += part;
    }
    return true;
}

void SeekDataDiscFile(DataDiscFile *file, unsigned long long offset)
{
    file->position = offset;
}

unsigned long long DataDiscFileSize(const DataDiscFile *file)
{
    return file->size;
}

void CloseDataDiscFile(DataDiscFile *file)
{
    delete file;
}
