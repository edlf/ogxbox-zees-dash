#ifndef BIT_WRITER_H_
#define BIT_WRITER_H_

// Numbers of any width one after the other, the highest bit first. No XDK headers.

#include <stdint.h>
#include <string>

class BitWriter
{
  public:
    BitWriter() : m_pending(0), m_pending_count(0)
    {
    }
    void Clear();
    // The lowest count bits of value, 32 at most
    void Put(uint32_t value, int count);
    void PutZeros(uint32_t count);
    // Zeros up to the next whole byte
    void Align();
    // Only what is in whole bytes
    const std::string &Bytes() const
    {
        return m_bytes;
    }

  private:
    std::string m_bytes;
    uint64_t m_pending; // The last bits, less than a byte
    int m_pending_count;
};

#endif // BIT_WRITER_H_
