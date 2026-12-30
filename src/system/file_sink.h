#ifndef FILE_SINK_H_
#define FILE_SINK_H_

#include "byte_stream.h"
#include "file_stream.h"

// Writes to an open file
class FileSink : public RewindableSink
{
  public:
    explicit FileSink(FileStream &file) : m_file(file)
    {
    }
    bool Write(const void *data, size_t size)
    {
        return m_file.Write(data, (DWORD)size);
    }
    bool GoBackTo(unsigned long long offset)
    {
        return m_file.Seek(offset) && m_file.Truncate();
    }

  private:
    FileStream &m_file;
};

#endif // FILE_SINK_H_
