#ifndef RAR5_DECODER_H_
#define RAR5_DECODER_H_

#include "rar_decoder.h"

// What WinRAR 5 and later pack with
class Rar5Decoder : public RarDecoder
{
  public:
    Rar5Decoder();
    RarResult Decode(RarInput &input, RarWindow &window);

  private:
    struct Block
    {
        uint32_t bits;
        bool is_last;
    };

    bool ReadBlockHeader(RarInput &input, Block &block);
    void ReadTables(RarInput &input);
    void DecodeSymbol(RarInput &input, RarWindow &window);
    uint32_t ReadDistance(RarInput &input);
    void ReadFilter(RarInput &input, RarWindow &window);

    HuffmanTable m_main;
    HuffmanTable m_distances;
    HuffmanTable m_low_distances;
    HuffmanTable m_repeat_lengths;
    RecentDistances m_recent;
    uint32_t m_last_length;
};

#endif // RAR5_DECODER_H_
