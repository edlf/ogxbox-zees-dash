#include "bit_writer.h"

static const int BYTE_BITS = 8;

void BitWriter::Clear()
{
    m_bytes.erase();
    m_pending = 0;
    m_pending_count = 0;
}

void BitWriter::Put(uint32_t value, int count)
{
    const uint64_t mask = ((uint64_t)1 << count) - 1;
    m_pending = (m_pending << count) | (value & mask);
    m_pending_count += count;
    while (m_pending_count >= BYTE_BITS)
    {
        m_pending_count -= BYTE_BITS;
        m_bytes += (char)(m_pending >> m_pending_count);
    }
}

void BitWriter::PutZeros(uint32_t count)
{
    static const uint32_t MOST = 32;
    while (count > MOST)
    {
        Put(0, MOST);
        count -= MOST;
    }
    Put(0, (int)count);
}

void BitWriter::Align()
{
    Put(0, (BYTE_BITS - m_pending_count) % BYTE_BITS);
}
