#include "zip_archive.h"
#include "file_names.h"
#include "miniz.h"
#include "translation.h"
#include <stdint.h>
#include <string.h>

static const mz_uint16 NAME_IS_UTF8 = 0x800;

struct ZipReader
{
    mz_zip_archive zip;
};

struct ZipOutput
{
    ByteSink *sink;
    bool stopped;
};

static size_t read_source(void *source, mz_uint64 offset, void *data, size_t size)
{
    return static_cast<ByteSource *>(source)->Read(offset, data, size) ? size : 0;
}

static size_t write_output(void *opaque, mz_uint64, const void *data, size_t size)
{
    ZipOutput *output = static_cast<ZipOutput *>(opaque);
    output->stopped = !output->sink->Write(data, size);
    return output->stopped ? 0 : size;
}

// miniz only gives it as the C library's time, which has a time zone
static unsigned int read_dos_time(ByteSource &source, uint64_t list_entry)
{
    const unsigned int time_offset = 12;
    unsigned char time[4] = {0};
    source.Read(list_entry + time_offset, time, sizeof(time));
    return time[0] | time[1] << 8 | time[2] << 16 | (unsigned int)time[3] << 24;
}

static ArchiveEntry to_entry(const mz_zip_archive_file_stat &file, bool is_folder)
{
    ArchiveEntry entry;
    const std::string name = file.m_filename;
    entry.path = CleanArchivePath((file.m_bit_flag & NAME_IS_UTF8) ? NameFromUtf8(name) : name);
    entry.is_folder = is_folder;
    entry.size = file.m_uncomp_size;
    return entry;
}

ZipArchive::ZipArchive(ByteSource &source) : m_source(source), m_reader(new ZipReader)
{
    memset(&m_reader->zip, 0, sizeof(m_reader->zip));
}

ZipArchive::~ZipArchive()
{
    mz_zip_reader_end(&m_reader->zip);
    delete m_reader;
}

bool ZipArchive::Open()
{
    mz_zip_archive &zip = m_reader->zip;
    zip.m_pRead = read_source;
    zip.m_pIO_opaque = &m_source;
    if (!mz_zip_reader_init(&zip, m_source.Size(), 0))
    {
        return Fail(Translated("It isn't a zip, or it's damaged."));
    }
    for (mz_uint i = 0; i < mz_zip_reader_get_num_files(&zip); i++)
    {
        mz_zip_archive_file_stat file;
        if (!mz_zip_reader_file_stat(&zip, i, &file))
        {
            return Fail(Translated("Its list of files is damaged."));
        }
        ArchiveEntry entry = to_entry(file, mz_zip_reader_is_file_a_directory(&zip, i) != 0);
        entry.modified = FromDosTime(read_dos_time(m_source, zip.m_central_directory_file_ofs + file.m_central_dir_ofs));
        m_entries.push_back(entry);
    }
    return true;
}

bool ZipArchive::Extract(size_t index, ByteSink &sink)
{
    mz_zip_archive &zip = m_reader->zip;
    mz_zip_archive_file_stat file;
    ZipOutput output = {&sink, false};
    m_error.erase();
    if (!mz_zip_reader_file_stat(&zip, (mz_uint)index, &file))
    {
        return Fail(Translated("The list of files is damaged."));
    }
    if (file.m_is_encrypted)
    {
        return Fail(Translated("It has a password."));
    }
    if (!file.m_is_supported)
    {
        return Fail(Translated("It's packed in a way this can't read."));
    }
    mz_zip_clear_last_error(&zip);
    if (mz_zip_reader_extract_to_callback(&zip, (mz_uint)index, write_output, &output, 0))
    {
        return true;
    }
    if (output.stopped)
    {
        return false;
    }
    return Fail(mz_zip_get_last_error(&zip) == MZ_ZIP_ALLOC_FAILED ? Translated("There isn't enough memory.") : Translated("It's damaged."));
}
