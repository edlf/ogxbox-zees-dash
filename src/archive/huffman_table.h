#ifndef HUFFMAN_TABLE_H_
#define HUFFMAN_TABLE_H_

#include "rar_input.h"

// Codes of up to 15 bits, given by their lengths alone
class HuffmanTable
{
  public:
    HuffmanTable();

    // The length in bits of each symbol's code, 0 for those that don't occur
    void Build(const unsigned char *lengths, size_t count);

    unsigned int Decode(RarInput &input) const
    {
        const unsigned int bits = input.Peek();
        const unsigned int quick = m_quick[bits >> (16 - QUICK_BITS)];
        if (quick != 0)
        {
            input.Skip(quick & 15);
            return quick >> 4;
        }
        return DecodeLong(input, bits);
    }

  private:
    static const unsigned int QUICK_BITS = 10;
    static const unsigned int LONGEST_CODE = 15;

    unsigned int DecodeLong(RarInput &input, unsigned int bits) const;
    void FillQuickTable();

    unsigned short m_quick[1 << QUICK_BITS]; // symbol * 16 + length, 0 for longer codes
    unsigned int m_limit[LONGEST_CODE + 1];  // 16 bits from here on have a longer code
    unsigned int m_first[LONGEST_CODE + 1];  // Where a length's symbols start
    std::vector<unsigned short> m_symbols;   // By code
};

#endif // HUFFMAN_TABLE_H_
