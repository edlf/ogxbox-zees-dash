#include "archive_file.h"
#include "path_utils.h"
#include "rar_parts.h"

// For everything else while an archive is unpacked
static const SIZE_T MEMORY_RESERVE = 8 * 1024 * 1024;

bool FileSource::Open(const std::string &path)
{
    m_position = 0;
    return m_file.Open(path, FileStream::READ);
}

unsigned long long FileSource::Size() const
{
    return m_file.Size();
}

bool FileSource::Read(unsigned long long offset, void *data, size_t size)
{
    if (offset != m_position && !m_file.Seek(offset))
    {
        return false;
    }
    m_position = offset;
    size_t done = 0;
    while (done < size)
    {
        DWORD read = 0;
        if (!m_file.Read(static_cast<char *>(data) + done, (DWORD)(size - done), read) || read == 0)
        {
            return false;
        }
        done += read;
        m_position += read;
    }
    return true;
}

FileParts::FileParts() : m_part(NULL), m_index(0)
{
}

FileParts::~FileParts()
{
    delete m_part;
}

ByteSource *FileParts::Part(size_t index)
{
    if (m_part != NULL && m_index == index)
    {
        return m_part;
    }
    delete m_part;
    m_part = new FileSource;
    m_index = index;
    if (!m_part->Open(RarPartName(m_first, index)))
    {
        delete m_part;
        m_part = NULL;
    }
    return m_part;
}

ArchiveFile::ArchiveFile() : m_archive(NULL)
{
}

ArchiveFile::~ArchiveFile()
{
    delete m_archive;
}

bool ArchiveFile::IsArchive(const std::string &path)
{
    const std::string extension = ExtensionOf(path);
    return extension == "zip" || extension == "rar" || extension == "xip";
}

bool ArchiveFile::Open(const std::string &path)
{
    MEMORYSTATUS memory;
    GlobalMemoryStatus(&memory);
    const SIZE_T available = (memory.dwAvailPhys > MEMORY_RESERVE) ? memory.dwAvailPhys - MEMORY_RESERVE : 0;
    delete m_archive;
    m_parts.SetFirst(path);
    m_archive = OpenArchive(m_parts, available, m_error);
    return m_archive != NULL;
}
