#ifndef HEAP_BLOCK_H_
#define HEAP_BLOCK_H_

#include <stddef.h>
#include <stdlib.h>

// Memory for something so large that it may not be there. A vector couldn't say
// so: the Xbox's STL has no exceptions.
class HeapBlock
{
  public:
    HeapBlock() : m_data(NULL), m_size(0)
    {
    }
    ~HeapBlock()
    {
        free(m_data);
    }

    // Zeros. What was there before is gone, also when it fails.
    bool Allocate(size_t size)
    {
        free(m_data);
        m_data = (unsigned char *)calloc(size, 1);
        m_size = (m_data == NULL) ? 0 : size;
        return m_data != NULL;
    }
    unsigned char *Data() const
    {
        return m_data;
    }
    size_t Size() const
    {
        return m_size;
    }

  private:
    HeapBlock(const HeapBlock &);
    HeapBlock &operator=(const HeapBlock &);

    unsigned char *m_data;
    size_t m_size;
};

#endif // HEAP_BLOCK_H_
