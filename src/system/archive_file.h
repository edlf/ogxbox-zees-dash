#ifndef ARCHIVE_FILE_H_
#define ARCHIVE_FILE_H_

#include "archive.h"
#include "file_stream.h"
#include "rar_input.h"
#include <string>

class FileSource : public ByteSource
{
  public:
    bool Open(const std::string &path);
    unsigned long long Size() const;
    bool Read(unsigned long long offset, void *data, size_t size);

  private:
    FileStream m_file;
    unsigned long long m_position;
};

// A rar's files, one open at a time
class FileParts : public ArchiveParts
{
  public:
    FileParts();
    ~FileParts();

    void SetFirst(const std::string &path)
    {
        m_first = path;
    }
    ByteSource *Part(size_t index);

  private:
    FileParts(const FileParts &);
    FileParts &operator=(const FileParts &);

    std::string m_first;
    FileSource *m_part;
    size_t m_index;
};

// A zip, rar or xip on any drive
class ArchiveFile
{
  public:
    ArchiveFile();
    ~ArchiveFile();

    static bool IsArchive(const std::string &path);

    bool Open(const std::string &path);
    const std::vector<ArchiveEntry> &Entries() const
    {
        return m_archive->Entries();
    }
    bool Extract(size_t index, ByteSink &sink)
    {
        return m_archive->Extract(index, sink);
    }
    // Why the last thing failed, empty if the sink stopped it
    const std::string &Error() const
    {
        return (m_archive != NULL) ? m_archive->Error() : m_error;
    }

  private:
    ArchiveFile(const ArchiveFile &);
    ArchiveFile &operator=(const ArchiveFile &);

    FileParts m_parts;
    Archive *m_archive;
    std::string m_error;
};

#endif // ARCHIVE_FILE_H_
