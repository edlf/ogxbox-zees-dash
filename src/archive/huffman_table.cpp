#include "huffman_table.h"
#include <string.h>

HuffmanTable::HuffmanTable()
{
    Build(NULL, 0);
}

void HuffmanTable::Build(const unsigned char *lengths, size_t count)
{
    m_symbols.clear();
    m_limit[0] = 0;
    m_first[0] = 0;
    for (unsigned int length = 1; length <= LONGEST_CODE; length++)
    {
        m_first[length] = (unsigned int)m_symbols.size();
        for (size_t symbol = 0; symbol < count; symbol++)
        {
            if (lengths[symbol] == length)
            {
                m_symbols.push_back((unsigned short)symbol);
            }
        }
        m_limit[length] = m_limit[length - 1] + ((unsigned int)(m_symbols.size() - m_first[length]) << (16 - length));
    }
    FillQuickTable();
}

void HuffmanTable::FillQuickTable()
{
    memset(m_quick, 0, sizeof(m_quick));
    unsigned int entry = 0;
    for (unsigned int length = 1; length <= QUICK_BITS; length++)
    {
        const unsigned int symbols_end = (length < LONGEST_CODE) ? m_first[length + 1] : (unsigned int)m_symbols.size();
        for (unsigned int index = m_first[length]; index < symbols_end; index++)
        {
            for (unsigned int copies = 1u << (QUICK_BITS - length); copies > 0 && entry < (1u << QUICK_BITS); copies--)
            {
                m_quick[entry++] = (unsigned short)(m_symbols[index] << 4 | length);
            }
        }
    }
}

unsigned int HuffmanTable::DecodeLong(RarInput &input, unsigned int bits) const
{
    for (unsigned int length = 1; length <= LONGEST_CODE; length++)
    {
        if (bits < m_limit[length])
        {
            input.Skip(length);
            const size_t index = m_first[length] + ((bits - m_limit[length - 1]) >> (16 - length));
            return (index < m_symbols.size()) ? m_symbols[index] : 0;
        }
    }
    input.Skip(LONGEST_CODE); // No such code: damaged data, which its checksum shows
    return 0;
}
