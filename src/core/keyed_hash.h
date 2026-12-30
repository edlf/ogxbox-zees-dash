#ifndef KEYED_HASH_H_
#define KEYED_HASH_H_

#include <stddef.h>

const size_t HASH_KEY_SIZE = 16;
const size_t HASH_SIZE = 20;

// HMAC-SHA1, which the console's kernel has. No XDK headers.
class KeyedHash
{
  public:
    virtual ~KeyedHash()
    {
    }
    virtual void Sign(const unsigned char key[HASH_KEY_SIZE], const unsigned char *data, size_t size, unsigned char digest[HASH_SIZE]) = 0;
};

#endif // KEYED_HASH_H_
