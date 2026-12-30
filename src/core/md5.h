#ifndef MD5_H_
#define MD5_H_

// No XDK headers

#include <stddef.h>
#include <stdint.h>
#include <string>

class Md5
{
  public:
    Md5();
    void Add(const void *data, size_t size);
    // Of everything added so far, 16 bytes
    std::string Digest() const;
    // The same as 32 lower case hexadecimal digits
    std::string HexDigest() const;

  private:
    static const size_t BLOCK_SIZE = 64;

    void AddBlock(const uint8_t *block);

    uint32_t m_state[4];
    uint64_t m_size;
    uint8_t m_block[BLOCK_SIZE]; // Not full yet
};

#endif // MD5_H_
