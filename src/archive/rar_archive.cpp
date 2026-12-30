#include "rar_archive.h"
#include "miniz.h"
#include "rar3_decoder.h"
#include "rar5_decoder.h"
#include "rar_headers.h"
#include "text_utils.h"
#include "translation.h"

static const size_t COPY_CHUNK = 256 * 1024;
static const size_t NO_FILE = (size_t)-1;

// For the files a solid archive has before the wanted one
class PassingSink : public ByteSink
{
  public:
    explicit PassingSink(ByteSink &wanted) : m_wanted(wanted)
    {
    }
    bool Write(const void *, size_t size)
    {
        return m_wanted.Pass(size);
    }

  private:
    ByteSink &m_wanted;
};

RarArchive::RarArchive(ArchiveParts &parts, size_t memory_max)
    : m_parts(parts), m_memory_max(memory_max), m_input(parts), m_decoder(NULL), m_next(NO_FILE), m_damaged(NO_FILE)
{
}

RarArchive::~RarArchive()
{
    delete m_decoder;
}

bool RarArchive::Open()
{
    RarHeaders headers(m_parts, m_entries, m_files);
    return headers.Read() || Fail(headers.Error());
}

bool RarArchive::Extract(size_t index, ByteSink &sink)
{
    const RarFile &file = m_files[index];
    m_error.erase();
    if (file.has_password)
    {
        return Fail(Translated("It has a password."));
    }
    switch (file.method)
    {
    case RarFile::STORED:
        return ExtractStored(file, sink);
    case RarFile::TOO_OLD:
        return Fail(Translated("It was packed with a WinRAR older than version 3."));
    case RarFile::TOO_NEW:
        return Fail(Translated("It was packed in a way only the newest WinRAR knows."));
    case RarFile::LINK:
        return Fail(Translated("It's only a link to another file."));
    default:
        return ExtractPacked(index, sink);
    }
}

bool RarArchive::ExtractStored(const RarFile &file, ByteSink &sink)
{
    std::vector<unsigned char> chunk(COPY_CHUNK);
    uint32_t crc = MZ_CRC32_INIT;
    uint64_t left = 0;
    for (size_t i = 0; i < file.pieces.size(); i++)
    {
        left += file.pieces[i].size;
    }
    m_input.Open(file.pieces);
    while (left > 0)
    {
        const size_t size = m_input.ReadBytes(&chunk[0], left < chunk.size() ? (size_t)left : chunk.size());
        if (size == 0)
        {
            return Fail(Translated("It's damaged or can't be read."));
        }
        if (!sink.Write(&chunk[0], size))
        {
            return false;
        }
        crc = (uint32_t)mz_crc32(crc, &chunk[0], size);
        left -= size;
    }
    return !file.has_crc || crc == file.crc || Fail(Translated("It's damaged."));
}

size_t RarArchive::FirstOfSolid(size_t index) const
{
    while (index > 0 && (m_files[index].is_solid || m_files[index].method == RarFile::STORED))
    {
        index--;
    }
    return index;
}

bool RarArchive::ExtractPacked(size_t index, ByteSink &sink)
{
    const size_t first = FirstOfSolid(index);
    if (m_damaged != NO_FILE && m_damaged >= first && m_damaged < index)
    {
        return Fail(Translated("It needs a file before it that couldn't be unpacked."));
    }
    if (m_next == NO_FILE || m_next <= first || m_next > index)
    {
        if (!StartDecoder(first))
        {
            return false;
        }
        m_next = first;
    }
    PassingSink passing(sink);
    while (m_next < index)
    {
        const bool is_packed = m_files[m_next].method != RarFile::STORED;
        if (is_packed && !Unpack(m_next, passing))
        {
            m_next = NO_FILE;
            return false;
        }
        m_next++;
    }
    const bool unpacked = Unpack(index, sink);
    m_next = unpacked ? index + 1 : NO_FILE;
    return unpacked && HasRightChecksum(m_files[index]);
}

// For the solid run of files that starts there. No more than their size is needed
// to look back.
bool RarArchive::StartDecoder(size_t first)
{
    uint64_t total = 0;
    uint32_t dictionary = 0;
    for (size_t i = first; i < m_files.size() && (i == first || m_files[i].is_solid || m_files[i].method == RarFile::STORED); i++)
    {
        total += m_entries[i].size;
        dictionary = (m_files[i].dictionary > dictionary) ? m_files[i].dictionary : dictionary;
    }
    const uint32_t window = (total < dictionary) ? (uint32_t)total : dictionary;
    delete m_decoder;
    m_decoder = NULL;
    if (window > m_memory_max || !m_window.Allocate(window))
    {
        return Fail(Say("Unpacking it takes %1 of memory.", FormatSize(window)));
    }
    size_t packed = first;
    while (packed + 1 < m_files.size() && m_files[packed].method == RarFile::STORED)
    {
        packed++;
    }
    if (m_files[packed].method == RarFile::RAR5)
    {
        m_decoder = new Rar5Decoder;
    }
    else
    {
        m_decoder = new Rar3Decoder(m_memory_max - window);
    }
    return true;
}

bool RarArchive::Unpack(size_t index, ByteSink &sink)
{
    const RarFile &file = m_files[index];
    m_input.Open(file.pieces);
    m_window.BeginFile(sink, m_entries[index].size);
    if (m_entries[index].size == 0)
    {
        return true;
    }
    const RarResult result = m_decoder->Decode(m_input, m_window);
    if (result == RAR_DONE && m_window.EndFile())
    {
        return true;
    }
    const bool is_stopped = result == RAR_STOPPED || m_window.IsStopped();
    m_damaged = is_stopped ? m_damaged : index;
    return FailWith(is_stopped ? RAR_STOPPED : (result == RAR_DONE) ? RAR_DAMAGED : result);
}

bool RarArchive::HasRightChecksum(const RarFile &file)
{
    return !file.has_crc || m_window.Crc() == file.crc || Fail(Translated("It's damaged."));
}

bool RarArchive::FailWith(RarResult result)
{
    if (result == RAR_STOPPED)
    {
        return false;
    }
    return Fail(result == RAR_NO_MEMORY ? Translated("Unpacking it takes too much memory.") : Translated("It's damaged."));
}
