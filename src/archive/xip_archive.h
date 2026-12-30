#ifndef XIP_ARCHIVE_H_
#define XIP_ARCHIVE_H_

#include "archive.h"

// The Microsoft dashboard's archives. Files aren't packed.
class XipArchive : public Archive
{
  public:
    // source must outlive it
    explicit XipArchive(ByteSource &source) : m_source(source)
    {
    }

    bool Open();
    bool Extract(size_t index, ByteSink &sink);

  private:
    XipArchive(const XipArchive &);
    XipArchive &operator=(const XipArchive &);

    ByteSource &m_source;
    std::vector<unsigned long long> m_offsets; // Of the entries in the source
};

#endif // XIP_ARCHIVE_H_
