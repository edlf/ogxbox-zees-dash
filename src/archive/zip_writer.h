#ifndef ZIP_WRITER_H_
#define ZIP_WRITER_H_

#include "byte_stream.h"
#include <string>
#include <vector>

struct ZipPacker;

// Writes a zip from start to end. Names are Latin-1, with backslashes.
class ZipWriter
{
  public:
    // sink must outlive it
    explicit ZipWriter(RewindableSink &sink);
    ~ZipWriter();

    // dos_time is ToDosTime()'s
    bool AddFolder(const std::string &path, unsigned int dos_time);
    bool BeginFile(const std::string &path, unsigned int dos_time);
    bool WriteFile(const void *data, size_t size);
    bool EndFile();
    // Instead of EndFile(): as if it had never begun
    bool DropFile();
    // The list of files, last
    bool Finish();
    bool IsEmpty() const
    {
        return m_items.empty();
    }
    // It's larger than a zip can be, not that the sink failed
    bool IsTooLarge() const
    {
        return m_too_large;
    }

    // For its own packer
    bool Write(const void *data, size_t size);

  private:
    struct Item
    {
        std::string name; // As it's in the zip
        unsigned int dos_time;
        unsigned int crc;
        unsigned long long packed_size;
        unsigned long long size;
        unsigned long long offset;
        bool is_folder;
    };

    ZipWriter(const ZipWriter &);
    ZipWriter &operator=(const ZipWriter &);

    bool BeginItem(const std::string &path, unsigned int dos_time, bool is_folder);
    bool WriteListEntry(const Item &item);

    RewindableSink &m_sink;
    ZipPacker *m_packer;
    std::vector<Item> m_items;
    unsigned long long m_written;
    bool m_too_large;
};

#endif // ZIP_WRITER_H_
