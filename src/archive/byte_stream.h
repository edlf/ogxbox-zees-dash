#ifndef BYTE_STREAM_H_
#define BYTE_STREAM_H_

// Where archives are read from and what is in them goes to. No XDK headers,
// like the rest of this folder.

#include <stddef.h>

class ByteSource
{
  public:
    virtual ~ByteSource()
    {
    }
    virtual unsigned long long Size() const = 0;
    // All of it, or it fails
    virtual bool Read(unsigned long long offset, void *data, size_t size) = 0;
};

class ByteSink
{
  public:
    virtual ~ByteSink()
    {
    }
    // False stops whoever writes
    virtual bool Write(const void *data, size_t size) = 0;
    // Bytes that had to be unpacked on the way to the ones wanted. False stops too.
    virtual bool Pass(size_t)
    {
        return true;
    }
};

class RewindableSink : public ByteSink
{
  public:
    // What was written from offset on is gone
    virtual bool GoBackTo(unsigned long long offset) = 0;
};

#endif // BYTE_STREAM_H_
