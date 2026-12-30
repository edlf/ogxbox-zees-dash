#ifndef RAR_ARCHIVE_H_
#define RAR_ARCHIVE_H_

#include "archive.h"
#include "rar_decoder.h"

// A file as the archive's headers describe it
struct RarFile
{
    enum Method
    {
        STORED,
        RAR3,
        RAR5,
        TOO_OLD,
        TOO_NEW,
        LINK
    };

    std::vector<RarPiece> pieces;
    uint32_t crc;
    bool has_crc;
    uint32_t dictionary;
    Method method;
    bool is_solid; // Goes on from the files before it
    bool has_password;
    bool goes_on; // In the next part
};

// Reads rars from version 3 on, also solid ones and those in several parts
class RarArchive : public Archive
{
  public:
    // memory_max is for what unpacking takes. parts must outlive it.
    RarArchive(ArchiveParts &parts, size_t memory_max);
    ~RarArchive();

    bool Open();
    bool Extract(size_t index, ByteSink &sink);

  private:
    RarArchive(const RarArchive &);
    RarArchive &operator=(const RarArchive &);

    bool ExtractStored(const RarFile &file, ByteSink &sink);
    bool ExtractPacked(size_t index, ByteSink &sink);
    size_t FirstOfSolid(size_t index) const;
    bool StartDecoder(size_t first);
    bool Unpack(size_t index, ByteSink &sink);
    bool HasRightChecksum(const RarFile &file);
    bool FailWith(RarResult result);

    ArchiveParts &m_parts;
    size_t m_memory_max;
    std::vector<RarFile> m_files; // One for each entry
    RarInput m_input;
    RarWindow m_window;
    RarDecoder *m_decoder;
    size_t m_next;    // The file the decoder is ready for
    size_t m_damaged; // The last one it couldn't get through, NO_FILE if there is none
};

#endif // RAR_ARCHIVE_H_
