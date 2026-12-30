#ifndef FILE_STREAM_H_
#define FILE_STREAM_H_

#include <xtl.h>
#include <string>

struct UsbFile;
struct DataDiscFile;

// An open file on any drive. What returns false leaves GetLastError()'s code.
class FileStream
{
  public:
    enum Mode
    {
        READ,
        WRITE_NEW, // Emptied if it exists
        WRITE_KEEP // Made if it doesn't
    };

    FileStream();
    // Closes it
    ~FileStream();

    bool Open(const std::string &path, Mode mode);
    // At the end read is 0
    bool Read(void *data, DWORD size, DWORD &read);
    // All of it, or it fails
    bool Write(const void *data, DWORD size);
    bool Seek(unsigned long long offset);
    unsigned long long Size() const;
    // The file ends where it was read or written last
    bool Truncate();
    // From when it's closed
    void SetModifiedTime(const FILETIME &modified);
    // False if the last of it couldn't be written
    bool Close();

  private:
    FileStream(const FileStream &);
    FileStream &operator=(const FileStream &);
    bool OpenNow(const std::string &path, Mode mode);

    HANDLE m_handle;
    UsbFile *m_usb;
    DataDiscFile *m_disc; // One of the three is open
    std::string m_path;
    FILETIME m_modified;
    bool m_sets_modified;
};

#endif // FILE_STREAM_H_
