#include "rar_headers.h"
#include "file_names.h"
#include "miniz.h"
#include "translation.h"
#include <string.h>

static const char RAR3_SIGNATURE[] = {'R', 'a', 'r', '!', 0x1A, 0x07, 0x00};
static const char RAR5_SIGNATURE[] = {'R', 'a', 'r', '!', 0x1A, 0x07, 0x01, 0x00};
static const char DAMAGED[] = "It's damaged.";
static const char HAS_PASSWORD[] = "It has a password.";
static const char NOT_FIRST_PART[] = "Open its first part instead.";
static const char MISSING_PART[] = "One of its parts is missing.";
static const unsigned int HEADER_SIZE_MAX = 0x200000;

enum Rar3Header
{
    RAR3_MAIN = 0x73,
    RAR3_FILE = 0x74,
    RAR3_END = 0x7B
};

enum Rar5Header
{
    RAR5_MAIN = 1,
    RAR5_FILE = 2,
    RAR5_ENCRYPTION = 4,
    RAR5_END = 5
};

// Numbers past the end are 0
struct RarHeaders::Fields
{
    std::vector<unsigned char> data;
    size_t position;
    size_t end;

    explicit Fields(size_t size) : data(size), position(0), end(size)
    {
    }

    unsigned int Byte()
    {
        return (position < end) ? data[position++] : 0;
    }
    unsigned int Word()
    {
        const unsigned int low = Byte();
        return low | Byte() << 8;
    }
    uint32_t Dword()
    {
        const uint32_t low = Word();
        return low | (uint32_t)Word() << 16;
    }
    uint64_t Variable()
    {
        uint64_t value = 0;
        unsigned int byte = 0x80;
        for (int shift = 0; shift < 64 && (byte & 0x80) != 0; shift += 7)
        {
            byte = Byte();
            value |= (uint64_t)(byte & 0x7F) << shift;
        }
        return value;
    }
    std::string Text(size_t size)
    {
        const size_t left = end - position;
        const size_t length = (size < left) ? size : left;
        const std::string text(data.begin() + position, data.begin() + position + length);
        position += length;
        return text;
    }
};

RarHeaders::RarHeaders(ArchiveParts &parts, std::vector<ArchiveEntry> &entries, std::vector<RarFile> &files)
    : m_parts(parts), m_entries(entries), m_files(files), m_part(0)
{
}

bool RarHeaders::Fail(const char *error)
{
    m_error = Translated(error);
    return false;
}

bool RarHeaders::Read()
{
    bool has_next = true;
    for (size_t index = 0; has_next; index++)
    {
        if (!ReadPart(index, has_next))
        {
            return false;
        }
    }
    return true;
}

bool RarHeaders::ReadPart(size_t index, bool &has_next)
{
    ByteSource *part = m_parts.Part(index);
    char signature[sizeof(RAR5_SIGNATURE)] = "";
    if (part == NULL)
    {
        return Fail(MISSING_PART);
    }
    m_part = index;
    has_next = false;
    if (part->Read(0, signature, sizeof(signature)))
    {
        if (memcmp(signature, RAR3_SIGNATURE, sizeof(RAR3_SIGNATURE)) == 0)
        {
            return ReadPart3(*part, index, has_next);
        }
        if (memcmp(signature, RAR5_SIGNATURE, sizeof(RAR5_SIGNATURE)) == 0)
        {
            return ReadPart5(*part, index, has_next);
        }
    }
    return Fail(DAMAGED);
}

// Files that go on in the next part are only one here
void RarHeaders::AddPiece(const ArchiveEntry &entry, const RarFile &file, bool continues)
{
    if (!continues || m_files.empty() || !m_files.back().goes_on)
    {
        m_entries.push_back(entry);
        m_files.push_back(file);
        return;
    }
    RarFile &known = m_files.back();
    known.pieces.push_back(file.pieces[0]);
    known.crc = file.crc; // Only the last piece has the whole file's
    known.has_crc = file.has_crc;
    known.goes_on = file.goes_on;
}

bool RarHeaders::ReadPart3(ByteSource &part, size_t index, bool &has_next)
{
    const size_t start_size = 7;
    uint64_t offset = sizeof(RAR3_SIGNATURE);
    while (offset + start_size <= part.Size())
    {
        Fields start(start_size);
        if (!part.Read(offset, &start.data[0], start_size))
        {
            return Fail(DAMAGED);
        }
        const unsigned int crc = start.Word();
        const unsigned int type = start.Byte();
        const unsigned int flags = start.Word();
        const unsigned int size = start.Word();
        if (size < start_size || offset + size > part.Size())
        {
            return Fail(DAMAGED);
        }
        Fields fields(size);
        if (!part.Read(offset, &fields.data[0], size))
        {
            return Fail(DAMAGED);
        }
        fields.position = start_size;
        // Comments inside headers, from before version 3, aren't in the checksum
        const bool has_old_comment = (type == RAR3_MAIN && (flags & 0x02) != 0) || (type == RAR3_FILE && (flags & 0x08) != 0);
        if (!has_old_comment && ((unsigned int)mz_crc32(MZ_CRC32_INIT, &fields.data[2], size - 2) & 0xFFFF) != crc)
        {
            return Fail(DAMAGED);
        }

        const uint64_t data_offset = offset + size;
        uint64_t data_size = 0;
        if (type == RAR3_FILE)
        {
            ReadFile3(fields, flags, data_offset);
            data_size = m_files.back().pieces.back().size;
            has_next = m_files.back().goes_on;
        }
        else if ((flags & 0x8000) != 0)
        {
            data_size = fields.Dword();
        }
        if (type == RAR3_MAIN && !ReadMain3(flags))
        {
            return false;
        }
        if (type == RAR3_END)
        {
            has_next = (flags & 0x01) != 0;
            break;
        }
        if (index == 0 && type == RAR3_FILE && m_files.size() == 1 && (flags & 0x01) != 0)
        {
            return Fail(NOT_FIRST_PART);
        }
        // So large that it would go back
        if (data_size > ~data_offset)
        {
            return Fail(DAMAGED);
        }
        offset = data_offset + data_size;
    }
    return true;
}

bool RarHeaders::ReadMain3(unsigned int flags)
{
    return (flags & 0x80) == 0 || Fail(HAS_PASSWORD);
}

// The plain name, then what is different in the one with all characters
static std::string decode_name3(const std::string &data)
{
    const size_t plain_size = data.find('\0');
    if (plain_size == std::string::npos)
    {
        return NameFromUtf8(data);
    }
    std::vector<unsigned int> name; // In UTF-16
    size_t position = plain_size + 1;
    const unsigned int high = (position < data.size()) ? (unsigned char)data[position++] : 0;
    unsigned int modes = 0;
    int modes_left = 0;
    while (position < data.size())
    {
        if (modes_left == 0)
        {
            modes = (unsigned char)data[position++];
            modes_left = 4;
            if (position >= data.size())
            {
                break;
            }
        }
        const unsigned int mode = modes >> 6;
        modes = (modes << 2) & 0xFF;
        modes_left--;
        unsigned int character = (unsigned char)data[position++];
        if (mode != 3)
        {
            const bool has_high_byte = mode == 2 && position < data.size();
            character |= (mode == 1) ? high << 8 : has_high_byte ? (unsigned int)(unsigned char)data[position++] << 8 : 0;
            name.push_back(character);
            continue;
        }
        const bool corrected = (character & 0x80) != 0 && position < data.size();
        const unsigned int correction = corrected ? (unsigned char)data[position++] : 0;
        for (unsigned int count = (character & 0x7F) + 2; count > 0 && name.size() < plain_size; count--)
        {
            const unsigned int low = ((unsigned char)data[name.size()] + correction) & 0xFF;
            name.push_back(corrected ? (high << 8) | low : low);
        }
    }
    return NameFromUtf16(name);
}

void RarHeaders::ReadFile3(Fields &fields, unsigned int flags, uint64_t data_offset)
{
    const unsigned int stored = 0x30;
    const unsigned int folder_flags = 0xE0;
    ArchiveEntry entry;
    RarFile file;
    uint64_t packed_size = fields.Dword();
    entry.size = fields.Dword();
    fields.Byte(); // The system it was packed on
    file.crc = fields.Dword();
    entry.modified = FromDosTime(fields.Dword());
    const unsigned int version = fields.Byte();
    const unsigned int method = fields.Byte();
    const unsigned int name_size = fields.Word();
    const uint32_t attributes = fields.Dword();
    if ((flags & 0x100) != 0)
    {
        packed_size |= (uint64_t)fields.Dword() << 32;
        entry.size |= (uint64_t)fields.Dword() << 32;
    }
    const std::string name = fields.Text(name_size);
    entry.path = CleanArchivePath((flags & 0x200) != 0 ? decode_name3(name) : name);
    entry.is_folder = (flags & folder_flags) == folder_flags || (version < 20 && (attributes & 0x10) != 0);

    file.has_crc = true;
    file.dictionary = entry.is_folder ? 0 : 0x10000u << ((flags & folder_flags) >> 5);
    file.method = (method == stored) ? RarFile::STORED : (version == 29 || version == 36) ? RarFile::RAR3 : RarFile::TOO_OLD;
    file.is_solid = (flags & 0x10) != 0;
    file.has_password = (flags & 0x04) != 0;
    file.goes_on = (flags & 0x02) != 0;
    const RarPiece piece = {m_part, data_offset, packed_size};
    file.pieces.push_back(piece);
    AddPiece(entry, file, (flags & 0x01) != 0);
}

bool RarHeaders::ReadPart5(ByteSource &part, size_t index, bool &has_next)
{
    const size_t start_size = 7; // The checksum and the longest size
    uint64_t offset = sizeof(RAR5_SIGNATURE);
    while (offset + start_size <= part.Size())
    {
        Fields start(start_size);
        if (!part.Read(offset, &start.data[0], start_size))
        {
            return Fail(DAMAGED);
        }
        const uint32_t crc = start.Dword();
        const uint64_t content_size = start.Variable();
        const size_t content_start = start.position;
        if (content_size == 0 || content_size > HEADER_SIZE_MAX)
        {
            return Fail(DAMAGED);
        }
        const size_t size = content_start + (size_t)content_size;
        Fields fields(size);
        if (!part.Read(offset, &fields.data[0], size) || (uint32_t)mz_crc32(MZ_CRC32_INIT, &fields.data[4], size - 4) != crc)
        {
            return Fail(DAMAGED);
        }
        fields.position = content_start;

        const uint64_t type = fields.Variable();
        const uint64_t flags = fields.Variable();
        const uint64_t extra_size = (flags & 0x01) != 0 ? fields.Variable() : 0;
        const uint64_t data_size = (flags & 0x02) != 0 ? fields.Variable() : 0;
        const uint64_t data_offset = offset + size;
        fields.end = (extra_size < size - fields.position) ? size - (size_t)extra_size : fields.position;
        if (type == RAR5_ENCRYPTION)
        {
            return Fail(HAS_PASSWORD);
        }
        if (type == RAR5_MAIN && index == 0 && !ReadMain5(fields))
        {
            return false;
        }
        if (type == RAR5_FILE)
        {
            const bool continues = (flags & 0x08) != 0;
            ArchiveEntry entry;
            RarFile file;
            file.goes_on = (flags & 0x10) != 0;
            const RarPiece piece = {m_part, data_offset, data_size};
            file.pieces.push_back(piece);
            ReadFile5(fields, entry, file);
            AddPiece(entry, file, continues);
            has_next = file.goes_on;
        }
        if (type == RAR5_END)
        {
            has_next = (fields.Variable() & 0x01) != 0;
            break;
        }
        // So large that it would go back
        if (data_size > ~data_offset)
        {
            return Fail(DAMAGED);
        }
        offset = data_offset + data_size;
    }
    return true;
}

bool RarHeaders::ReadMain5(Fields &fields)
{
    const uint64_t flags = fields.Variable();
    const uint64_t number = (flags & 0x02) != 0 ? fields.Variable() : 0;
    return number == 0 || Fail(NOT_FIRST_PART);
}

void RarHeaders::ReadFile5(Fields &fields, ArchiveEntry &entry, RarFile &file)
{
    const uint64_t largest_dictionary = 0x80000000;
    const uint64_t flags = fields.Variable();
    entry.is_folder = (flags & 0x01) != 0;
    entry.size = fields.Variable();
    fields.Variable(); // Attributes
    entry.modified.is_local = false;
    entry.modified.seconds = (flags & 0x02) != 0 ? fields.Dword() : 0;
    file.has_crc = (flags & 0x04) != 0;
    file.crc = file.has_crc ? fields.Dword() : 0;
    const uint64_t packing = fields.Variable();
    fields.Variable(); // The system it was packed on
    const size_t name_size = (size_t)fields.Variable();
    entry.path = CleanArchivePath(NameFromUtf8(fields.Text(name_size)));

    const bool is_stored = ((packing >> 7) & 7) == 0;
    const uint64_t dictionary = entry.is_folder ? 0 : 0x20000ull << ((packing >> 10) & 15);
    file.dictionary = (uint32_t)(dictionary < largest_dictionary ? dictionary : largest_dictionary);
    file.method = is_stored ? RarFile::STORED : (packing & 0x3F) == 0 ? RarFile::RAR5 : RarFile::TOO_NEW;
    file.is_solid = (packing & 0x40) != 0;
    file.has_password = false;
    fields.end = fields.data.size();
    ReadExtras5(fields, entry, file);
}

void RarHeaders::ReadExtras5(Fields &fields, ArchiveEntry &entry, RarFile &file)
{
    const uint64_t extra_encryption = 1;
    const uint64_t extra_time = 3;
    const uint64_t extra_link = 5;
    const uint64_t seconds_1601_to_1970 = 11644473600ull;
    while (fields.position < fields.end)
    {
        const uint64_t size = fields.Variable();
        const uint64_t left = fields.end - fields.position;
        const size_t next = fields.position + (size_t)(size < left ? size : left);
        const uint64_t type = fields.Variable();
        file.has_password = file.has_password || type == extra_encryption;
        file.method = (type == extra_link) ? RarFile::LINK : file.method;
        if (type == extra_time)
        {
            const uint64_t flags = fields.Variable();
            const bool has_modified = (flags & 0x02) != 0;
            const uint32_t low = has_modified ? fields.Dword() : 0;
            if (has_modified && (flags & 0x01) != 0)
            {
                entry.modified.seconds = low;
            }
            else if (has_modified)
            {
                const uint64_t ticks = low | (uint64_t)fields.Dword() << 32;
                entry.modified.seconds = ticks / 10000000 - seconds_1601_to_1970;
            }
        }
        fields.position = next;
    }
}
