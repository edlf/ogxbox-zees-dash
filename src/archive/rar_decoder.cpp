#include "rar_decoder.h"

void ReadLengthCodes(RarInput &input, HuffmanTable &table)
{
    const int codes = 20;
    const unsigned int longest = 15;
    unsigned char lengths[codes] = {0};
    for (int i = 0; i < codes; i++)
    {
        const unsigned int length = input.Read(4);
        const unsigned int zeros = (length == longest) ? input.Read(4) : 0;
        if (zeros == 0)
        {
            lengths[i] = (unsigned char)length;
        }
        else
        {
            i += zeros + 1; // One more than that are 0
        }
    }
    table.Build(lengths, codes);
}

RecentDistances::RecentDistances()
{
    for (int i = 0; i < COUNT; i++)
    {
        m_distances[i] = 0;
    }
}

void RecentDistances::Add(uint32_t distance)
{
    for (int i = COUNT - 1; i > 0; i--)
    {
        m_distances[i] = m_distances[i - 1];
    }
    m_distances[0] = distance;
}

uint32_t RecentDistances::Use(int index)
{
    const uint32_t distance = m_distances[index];
    for (int i = index; i > 0; i--)
    {
        m_distances[i] = m_distances[i - 1];
    }
    m_distances[0] = distance;
    return distance;
}
