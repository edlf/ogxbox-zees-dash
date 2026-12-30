#ifndef RAR_INPUT_H_
#define RAR_INPUT_H_

#include "byte_stream.h"
#include <stdint.h>
#include <vector>

// A large rar can come in several files
class ArchiveParts
{
  public:
    virtual ~ArchiveParts()
    {
    }
    // 0 is the first. NULL if there is no such part; the one before may be gone
    // afterwards.
    virtual ByteSource *Part(size_t index) = 0;
};

// Where some of a file's packed data is
struct RarPiece
{
    size_t part;
    uint64_t offset;
    uint64_t size;
};

// Packed data, read as bits (the high ones first) or bytes. After its end come
// zeros.
class RarInput
{
  public:
    explicit RarInput(ArchiveParts &parts);

    void Open(const std::vector<RarPiece> &pieces);
    // Bytes, up to size; fewer only at the end. Not to be mixed with bits.
    size_t ReadBytes(void *data, size_t size);

    // The next 16 bits, without moving on
    unsigned int Peek()
    {
        while (m_bit_count < 16)
        {
            m_bits |= (uint32_t)NextByte() << (24 - m_bit_count);
            m_bit_count += 8;
        }
        return m_bits >> 16;
    }
    // Up to 16
    void Skip(unsigned int count)
    {
        m_bits <<= count;
        m_bit_count -= count;
        m_bits_read += count;
    }
    // Up to 16
    unsigned int Read(unsigned int count)
    {
        const unsigned int value = Peek() >> (16 - count);
        Skip(count);
        return value;
    }
    uint32_t ReadLong(unsigned int count)
    {
        const uint32_t high = (count > 16) ? (uint32_t)Read(count - 16) << 16 : 0;
        return high | Read(count > 16 ? 16 : count);
    }
    void SkipToByte()
    {
        Peek();
        Skip(m_bit_count & 7);
    }
    // Since it was opened, starts again at 0 after the largest number
    uint32_t BitsRead() const
    {
        return m_bits_read;
    }
    // More was read than there is
    bool IsPastEnd() const
    {
        return m_missing_bytes * 8 > m_bit_count;
    }

  private:
    unsigned char NextByte()
    {
        return (m_position < m_buffered || Refill()) ? m_buffer[m_position++] : MissingByte();
    }
    bool Refill();
    unsigned char MissingByte();

    ArchiveParts &m_parts;
    std::vector<RarPiece> m_pieces;
    size_t m_piece;
    uint64_t m_piece_position;
    std::vector<unsigned char> m_buffer;
    size_t m_position;
    size_t m_buffered;
    uint32_t m_bits;
    unsigned int m_bit_count;
    uint32_t m_bits_read;
    uint32_t m_missing_bytes;
};

#endif // RAR_INPUT_H_
