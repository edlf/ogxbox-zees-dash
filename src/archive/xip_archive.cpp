#include "xip_archive.h"
#include "translation.h"
#include <string.h>

static const char XIP_MAGIC[] = "XIP0";
static const size_t HEADER_SIZE = 16;
static const size_t FILE_RECORD_SIZE = 16;
static const size_t NAME_RECORD_SIZE = 4;
static const size_t LIST_MAX_SIZE = 4 * 1024 * 1024;
static const size_t COPY_SIZE = 64 * 1024;
// A part of one of the archive's vertex buffers, not a file of its own
static const unsigned int TYPE_MODEL = 4;

static unsigned int word_at(const unsigned char *data)
{
    return data[0] | (data[1] << 8);
}

static unsigned int dword_at(const unsigned char *data)
{
    return word_at(data) | (word_at(data + 2) << 16);
}

bool XipArchive::Open()
{
    const std::string damaged = Translated("It isn't a xip, or it's damaged.");
    unsigned char header[HEADER_SIZE];
    if (!m_source.Read(0, header, sizeof(header)) || memcmp(header, XIP_MAGIC, 4) != 0)
    {
        return Fail(damaged);
    }
    const size_t data_offset = dword_at(header + 4);
    const size_t file_count = word_at(header + 8);
    const size_t name_count = word_at(header + 10);
    const size_t names_offset = HEADER_SIZE + file_count * FILE_RECORD_SIZE + name_count * NAME_RECORD_SIZE;
    if (data_offset < names_offset || data_offset > LIST_MAX_SIZE || data_offset > m_source.Size())
    {
        return Fail(damaged);
    }
    std::vector<unsigned char> list(data_offset + 1); // So the last name ends
    if (!m_source.Read(0, &list[0], data_offset))
    {
        return Fail(Translated("It can't be read."));
    }
    for (size_t i = 0; i < name_count; i++)
    {
        const unsigned char *const name = &list[HEADER_SIZE + file_count * FILE_RECORD_SIZE + i * NAME_RECORD_SIZE];
        const size_t file_index = word_at(name);
        const size_t name_offset = names_offset + word_at(name + 2);
        if (file_index >= file_count || name_offset >= data_offset)
        {
            return Fail(damaged);
        }
        const unsigned char *const file = &list[HEADER_SIZE + file_index * FILE_RECORD_SIZE];
        if (dword_at(file + 8) != TYPE_MODEL)
        {
            const ArchiveTime modified = {dword_at(file + 12), false};
            const ArchiveEntry entry = {CleanArchivePath(reinterpret_cast<const char *>(&list[name_offset])), false, dword_at(file + 4), modified};
            m_entries.push_back(entry);
            m_offsets.push_back((unsigned long long)data_offset + dword_at(file));
        }
    }
    return true;
}

bool XipArchive::Extract(size_t index, ByteSink &sink)
{
    m_error.erase();
    std::vector<unsigned char> buffer(COPY_SIZE);
    unsigned long long offset = m_offsets[index];
    unsigned long long left = m_entries[index].size;
    if (offset + left > m_source.Size())
    {
        return Fail(Translated("It's damaged: the end is missing."));
    }
    while (left > 0)
    {
        const size_t size = (left < buffer.size()) ? (size_t)left : buffer.size();
        if (!m_source.Read(offset, &buffer[0], size))
        {
            return Fail(Translated("It can't be read."));
        }
        if (!sink.Write(&buffer[0], size))
        {
            return false;
        }
        offset += size;
        left -= size;
    }
    return true;
}
