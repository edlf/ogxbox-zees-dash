#ifndef RAR_WINDOW_H_
#define RAR_WINDOW_H_

#include "byte_stream.h"
#include "heap_block.h"
#include "rar_filters.h"
#include <vector>

// The data last unpacked, which what follows refers to, on its way to a file
class RarWindow
{
  public:
    // The longest match, with room to spare
    static const uint32_t ROOM = 0x2000;

    RarWindow();

    // size is how far back data refers to; false if there isn't enough memory
    bool Allocate(uint32_t size);
    // The next file's bytes go to sink, only file_size of them
    void BeginFile(ByteSink &sink, uint64_t file_size);
    // The rest of them. False if some are missing, or see IsStopped().
    bool EndFile();

    void Put(unsigned char byte)
    {
        m_data[m_position++] = byte;
        m_position = (m_position == m_size) ? 0 : m_position;
        m_unpacked++;
    }
    // length bytes from distance back again
    void Copy(uint32_t length, uint32_t distance);
    void AddFilter(const RarFilter &filter);
    // Before each Put() and Copy(): makes room if needed. False if it can't.
    bool HasRoom()
    {
        return (int32_t)(m_unpacked - m_flush_at) < 0 || Flush();
    }
    // Bytes since the start, starts again at 0 after the largest number
    uint32_t Unpacked() const
    {
        return m_unpacked;
    }
    // The data can't be right
    bool IsDamaged() const
    {
        return m_damaged;
    }
    // The sink didn't want more
    bool IsStopped() const
    {
        return m_stopped;
    }
    uint32_t Crc() const
    {
        return m_crc;
    }

  private:
    bool Flush();
    bool WriteFiltered();
    bool WriteUntil(uint32_t end);
    bool WriteOut(const unsigned char *data, size_t size);
    size_t PositionOf(uint32_t unpacked) const;

    HeapBlock m_memory;
    unsigned char *m_data;
    uint32_t m_size;
    uint32_t m_position;
    uint32_t m_filled; // Up to m_size
    uint32_t m_unpacked;
    uint32_t m_written;
    uint32_t m_flush_at;
    std::vector<RarFilter> m_filters;
    std::vector<unsigned char> m_block;
    ByteSink *m_sink;
    uint64_t m_file_left;
    uint32_t m_file_offset;
    uint64_t m_surplus; // Bytes after the file's end
    uint32_t m_crc;
    bool m_damaged;
    bool m_stopped;
};

#endif // RAR_WINDOW_H_
