#include "picture_reader.h"
#include "file_stream.h"
#include "files.h"
#include "picture_size.h"
#include "text_utils.h"
#include "translation.h"

static const unsigned long long PICTURE_FILE_MAX = 16 * 1024 * 1024;
// Unpacking takes this for each pixel, and some for the texture and the rest
static const unsigned long long PIXEL_BYTES = 4;
static const unsigned long long MEMORY_RESERVE = 7 * 1024 * 1024;

static bool read_file(const std::string &path, std::vector<unsigned char> &data)
{
    FileStream file;
    DWORD read = 0;
    if (!file.Open(path, FileStream::READ))
    {
        return false;
    }
    data.resize((size_t)file.Size());
    return data.empty() || (file.Read(&data[0], (DWORD)data.size(), read) && read == data.size());
}

static unsigned long long free_memory()
{
    MEMORYSTATUS memory;
    GlobalMemoryStatus(&memory);
    return (memory.dwAvailPhys > MEMORY_RESERVE) ? memory.dwAvailPhys - MEMORY_RESERVE : 0;
}

std::string ReadPictureFile(const std::string &path, std::vector<unsigned char> &data)
{
    static const char too_large[] = "The picture is too large for the console's memory.";
    FileEntry entry;
    PictureSize size;
    if (!FindItem(path, entry))
    {
        return DescribeFileError(GetLastError());
    }
    if (entry.size > PICTURE_FILE_MAX || entry.size > free_memory())
    {
        return Translated(too_large);
    }
    if (!read_file(path, data))
    {
        return DescribeFileError(GetLastError());
    }
    if (!data.empty() && ReadPictureSize(&data[0], data.size(), size) && size.height > free_memory() / PIXEL_BYTES / size.width)
    {
        return FormatText("%u x %u: ", size.width, size.height) + Translated(too_large);
    }
    return "";
}
