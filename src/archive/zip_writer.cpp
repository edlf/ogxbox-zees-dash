#include "zip_writer.h"
#include "file_names.h"
#include "miniz.h"

static const unsigned int LOCAL_HEADER = 0x04034B50;
static const unsigned int SIZES_AFTER_DATA = 0x08074B50;
static const unsigned int LIST_ENTRY = 0x02014B50;
static const unsigned int LIST_END = 0x06054B50;
static const unsigned int ZIP_VERSION = 20;
static const unsigned int FLAG_SIZES_AFTER_DATA = 0x0008;
static const unsigned int FLAG_UTF8 = 0x0800;
static const unsigned int METHOD_DEFLATE = 8;
static const unsigned int DOS_FOLDER = 0x10;
static const unsigned long long ZIP_SIZE_MAX = 0xFFFFFFFF;
static const size_t ZIP_ITEMS_MAX = 0xFFFF;
// A compromise: the Xbox's processor is slower than its disk
static const mz_uint PACK_PROBES = 32;

struct ZipPacker
{
    tdefl_compressor deflate;
};

// Little endian numbers in a row
class ZipRecord
{
  public:
    ZipRecord &Word(unsigned int value)
    {
        m_bytes += (char)value;
        m_bytes += (char)(value >> 8);
        return *this;
    }
    ZipRecord &Dword(unsigned int value)
    {
        return Word(value & 0xFFFF).Word(value >> 16);
    }
    ZipRecord &Text(const std::string &text)
    {
        m_bytes += text;
        return *this;
    }
    const std::string &Bytes() const
    {
        return m_bytes;
    }

  private:
    std::string m_bytes;
};

static mz_bool write_packed(const void *data, int size, void *writer)
{
    return static_cast<ZipWriter *>(writer)->Write(data, size) ? MZ_TRUE : MZ_FALSE;
}

static std::string zip_name(const std::string &path)
{
    std::string name = NameToUtf8(path);
    for (size_t i = 0; i < name.size(); i++)
    {
        name[i] = (name[i] == '\\') ? '/' : name[i];
    }
    return name;
}

ZipWriter::ZipWriter(RewindableSink &sink) : m_sink(sink), m_packer(new ZipPacker), m_written(0), m_too_large(false)
{
}

ZipWriter::~ZipWriter()
{
    delete m_packer;
}

bool ZipWriter::Write(const void *data, size_t size)
{
    m_too_large = m_too_large || m_written + size > ZIP_SIZE_MAX;
    if (m_too_large || !m_sink.Write(data, size))
    {
        return false;
    }
    m_written += size;
    return true;
}

bool ZipWriter::BeginItem(const std::string &path, unsigned int dos_time, bool is_folder)
{
    m_too_large = m_too_large || m_items.size() == ZIP_ITEMS_MAX;
    if (m_too_large)
    {
        return false;
    }
    const Item item = {zip_name(path) + (is_folder ? "/" : ""), dos_time, 0, 0, 0, m_written, is_folder};
    m_items.push_back(item);
    ZipRecord header;
    header.Dword(LOCAL_HEADER).Word(ZIP_VERSION);
    header.Word(FLAG_UTF8 | (is_folder ? 0 : FLAG_SIZES_AFTER_DATA)).Word(is_folder ? 0 : METHOD_DEFLATE).Dword(dos_time);
    header.Dword(0).Dword(0).Dword(0).Word((unsigned int)item.name.size()).Word(0).Text(item.name);
    return Write(header.Bytes().data(), header.Bytes().size());
}

bool ZipWriter::AddFolder(const std::string &path, unsigned int dos_time)
{
    return BeginItem(path, dos_time, true);
}

bool ZipWriter::BeginFile(const std::string &path, unsigned int dos_time)
{
    if (!BeginItem(path, dos_time, false))
    {
        return false;
    }
    m_items.back().packed_size = m_written; // Until the end is known
    return tdefl_init(&m_packer->deflate, write_packed, this, PACK_PROBES) == TDEFL_STATUS_OKAY;
}

bool ZipWriter::WriteFile(const void *data, size_t size)
{
    Item &item = m_items.back();
    item.crc = (unsigned int)mz_crc32(item.crc, static_cast<const unsigned char *>(data), size);
    item.size += size;
    m_too_large = m_too_large || item.size > ZIP_SIZE_MAX;
    return !m_too_large && tdefl_compress_buffer(&m_packer->deflate, data, size, TDEFL_NO_FLUSH) == TDEFL_STATUS_OKAY;
}

bool ZipWriter::EndFile()
{
    if (tdefl_compress_buffer(&m_packer->deflate, NULL, 0, TDEFL_FINISH) != TDEFL_STATUS_DONE)
    {
        return false;
    }
    Item &item = m_items.back();
    item.packed_size = m_written - item.packed_size;
    ZipRecord sizes;
    sizes.Dword(SIZES_AFTER_DATA).Dword(item.crc).Dword((unsigned int)item.packed_size).Dword((unsigned int)item.size);
    return Write(sizes.Bytes().data(), sizes.Bytes().size());
}

bool ZipWriter::DropFile()
{
    m_written = m_items.back().offset;
    m_items.pop_back();
    return m_sink.GoBackTo(m_written);
}

bool ZipWriter::WriteListEntry(const Item &item)
{
    ZipRecord entry;
    entry.Dword(LIST_ENTRY).Word(ZIP_VERSION).Word(ZIP_VERSION);
    entry.Word(FLAG_UTF8 | (item.is_folder ? 0 : FLAG_SIZES_AFTER_DATA)).Word(item.is_folder ? 0 : METHOD_DEFLATE).Dword(item.dos_time);
    entry.Dword(item.crc).Dword((unsigned int)item.packed_size).Dword((unsigned int)item.size);
    entry.Word((unsigned int)item.name.size()).Word(0).Word(0).Word(0).Word(0);
    entry.Dword(item.is_folder ? DOS_FOLDER : 0).Dword((unsigned int)item.offset).Text(item.name);
    return Write(entry.Bytes().data(), entry.Bytes().size());
}

bool ZipWriter::Finish()
{
    const unsigned long long list_start = m_written;
    for (size_t i = 0; i < m_items.size(); i++)
    {
        if (!WriteListEntry(m_items[i]))
        {
            return false;
        }
    }
    const unsigned int count = (unsigned int)m_items.size();
    ZipRecord end;
    end.Dword(LIST_END).Word(0).Word(0).Word(count).Word(count);
    end.Dword((unsigned int)(m_written - list_start)).Dword((unsigned int)list_start).Word(0);
    return Write(end.Bytes().data(), end.Bytes().size());
}
