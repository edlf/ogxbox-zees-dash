#ifndef ZIP_ARCHIVE_H_
#define ZIP_ARCHIVE_H_

#include "archive.h"

struct ZipReader;

class ZipArchive : public Archive
{
  public:
    // source must outlive it
    explicit ZipArchive(ByteSource &source);
    ~ZipArchive();

    bool Open();
    bool Extract(size_t index, ByteSink &sink);

  private:
    ZipArchive(const ZipArchive &);
    ZipArchive &operator=(const ZipArchive &);

    ByteSource &m_source;
    ZipReader *m_reader;
};

#endif // ZIP_ARCHIVE_H_
