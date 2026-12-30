#ifndef ARCHIVE_H_
#define ARCHIVE_H_

#include "byte_stream.h"
#include <string>
#include <vector>

// Seconds since 1970. Zips and old rars only know the local time.
struct ArchiveTime
{
    unsigned long long seconds;
    bool is_local;
};

struct ArchiveEntry
{
    std::string path; // "Games\Halo\default.xbe", never above the archive's top
    bool is_folder;
    unsigned long long size;
    ArchiveTime modified;
};

class Archive
{
  public:
    virtual ~Archive()
    {
    }

    const std::vector<ArchiveEntry> &Entries() const
    {
        return m_entries;
    }
    // One file's bytes, all of them if it's true. Quickest in the entries' order.
    virtual bool Extract(size_t index, ByteSink &sink) = 0;
    // Why the last thing failed, empty if the sink stopped it
    const std::string &Error() const
    {
        return m_error;
    }

  protected:
    bool Fail(const std::string &error)
    {
        m_error = error;
        return false;
    }

    std::vector<ArchiveEntry> m_entries;
    std::string m_error;
};

// The zip, rar or xip in the first part, NULL with the reason in error if it can't be
// read. Unpacking may use memory_max bytes. The caller deletes it before parts.
class ArchiveParts;
Archive *OpenArchive(ArchiveParts &parts, size_t memory_max, std::string &error);

// With single backslashes, and without what would lead out of the folder it's
// extracted to
std::string CleanArchivePath(const std::string &path);
// A date and time as DOS packs them
ArchiveTime FromDosTime(unsigned int packed);
unsigned int ToDosTime(int year, int month, int day, int hour, int minute, int second);

// What is directly in folder ("" for the top), also folders that only show in the
// paths of their files. The entries' paths are names here.
std::vector<ArchiveEntry> ListArchiveFolder(const std::vector<ArchiveEntry> &entries, const std::string &folder);

#endif // ARCHIVE_H_
