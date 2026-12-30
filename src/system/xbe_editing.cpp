#include "xbe_editing.h"
#include "file_stream.h"
#include "xbe_edit.h"
#include "xbe_header.h"

static bool read_header(const std::string &path, std::string &header)
{
    FileStream file;
    DWORD read = 0;
    header.assign(XBE_HEADER_READ_SIZE, '\0');
    const bool ok = file.Open(path, FileStream::READ) && file.Read(&header[0], (DWORD)header.size(), read);
    header.resize(ok ? read : 0);
    return ok;
}

static bool write_header(const std::string &path, const std::string &header)
{
    FileStream file;
    return file.Open(path, FileStream::WRITE_KEEP) && file.Write(header.data(), (DWORD)header.size()) && file.Close();
}

bool WriteXbeTitle(const std::string &path, const std::string &title)
{
    std::string header;
    if (!read_header(path, header))
    {
        return false;
    }
    if (header.empty() || !SetXbeTitle(reinterpret_cast<unsigned char *>(&header[0]), header.size(), title))
    {
        SetLastError(ERROR_BAD_FORMAT);
        return false;
    }
    return write_header(path, header);
}
