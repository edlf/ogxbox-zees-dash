#ifndef RAR_DECODER_H_
#define RAR_DECODER_H_

#include "huffman_table.h"
#include "rar_input.h"
#include "rar_window.h"

enum RarResult
{
    RAR_DONE,
    RAR_DAMAGED,
    RAR_STOPPED, // By the sink
    RAR_NO_MEMORY
};

// Unpacks files one after the other, each may go on from the last
class RarDecoder
{
  public:
    virtual ~RarDecoder()
    {
    }
    // Between the window's BeginFile() and EndFile()
    virtual RarResult Decode(RarInput &input, RarWindow &window) = 0;
};

// The lengths of the codes that the other codes' lengths are packed with
void ReadLengthCodes(RarInput &input, HuffmanTable &table);
// The distances of the last matches, which are likely to come again
class RecentDistances
{
  public:
    static const int COUNT = 4;

    RecentDistances();
    void Add(uint32_t distance);
    // Moves it to the front
    uint32_t Use(int index);
    uint32_t Last() const
    {
        return m_distances[0];
    }

  private:
    uint32_t m_distances[COUNT];
};

#endif // RAR_DECODER_H_
