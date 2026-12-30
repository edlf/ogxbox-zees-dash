#include "xbe_file.h"
#include "launch_data.h"
#include "path_utils.h"
#include <xtl.h>

// Title images are 128x128, 10 KB as DXT1 and 64 KB uncompressed
static const unsigned int TITLE_IMAGE_MAX_SIZE = 256 * 1024;

static std::vector<unsigned char> read_part(const std::string &path, unsigned int offset, unsigned int size)
{
    std::vector<unsigned char> data(size);
    HANDLE file = CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD read = 0;
    if (file != INVALID_HANDLE_VALUE)
    {
        if (size == 0 || SetFilePointer(file, offset, NULL, FILE_BEGIN) == 0xFFFFFFFF || !ReadFile(file, &data[0], size, &read, NULL))
        {
            read = 0;
        }
        CloseHandle(file);
    }
    data.resize(read);
    return data;
}

bool ReadXbeInfo(const std::string &path, XbeInfo &info)
{
    const std::vector<unsigned char> header = read_part(path, 0, XBE_HEADER_READ_SIZE);
    return !header.empty() && ParseXbeHeader(&header[0], header.size(), info);
}

std::vector<unsigned char> ReadXbeTitleImage(const std::string &path)
{
    XbeInfo info;
    if (!ReadXbeInfo(path, info) || info.image_size == 0 || info.image_size > TITLE_IMAGE_MAX_SIZE)
    {
        return std::vector<unsigned char>();
    }
    return read_part(path, info.image_offset, info.image_size);
}

void LaunchXbe(const Drives &drives, const std::string &path, const std::string &argument)
{
    const std::string folder = drives.DevicePath(ParentPath(path));
    if (folder.empty() || !Drives::Link('D', folder))
    {
        return;
    }
    LAUNCH_DATA data;
    memcpy(data.Data, MakeLaunchData(argument).data(), sizeof(data.Data));
    XLaunchNewImage(("D:\\" + FileNameOf(path)).c_str(), argument.empty() ? NULL : &data);
    drives.RestoreDvdLetter();
}

void LaunchDefaultDashboard()
{
    LD_LAUNCH_DASHBOARD launch = {XLD_LAUNCH_DASHBOARD_MAIN_MENU};
    XLaunchNewImage(NULL, (LAUNCH_DATA *)&launch);
}
