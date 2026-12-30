#ifndef RAR_HEADERS_H_
#define RAR_HEADERS_H_

#include "archive.h"
#include "rar_archive.h"

// Reads the list of files, which is spread over the archive and its parts
class RarHeaders
{
  public:
    RarHeaders(ArchiveParts &parts, std::vector<ArchiveEntry> &entries, std::vector<RarFile> &files);

    // False with the reason in Error()
    bool Read();
    const std::string &Error() const
    {
        return m_error;
    }

  private:
    // Takes a header apart
    struct Fields;

    bool Fail(const char *error);
    bool ReadPart(size_t index, bool &has_next);
    bool ReadPart3(ByteSource &part, size_t index, bool &has_next);
    bool ReadPart5(ByteSource &part, size_t index, bool &has_next);
    bool ReadMain3(unsigned int flags);
    void ReadFile3(Fields &fields, unsigned int flags, uint64_t data_offset);
    bool ReadMain5(Fields &fields);
    void ReadFile5(Fields &fields, ArchiveEntry &entry, RarFile &file);
    void ReadExtras5(Fields &fields, ArchiveEntry &entry, RarFile &file);
    void AddPiece(const ArchiveEntry &entry, const RarFile &file, bool continues);

    ArchiveParts &m_parts;
    std::vector<ArchiveEntry> &m_entries;
    std::vector<RarFile> &m_files;
    size_t m_part;
    std::string m_error;
};

#endif // RAR_HEADERS_H_
