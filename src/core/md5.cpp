#include "md5.h"
#include "text_utils.h"
#include <string.h>

// RFC 1321

static const uint32_t g_Sines[64] = {0xd76aa478,
                                     0xe8c7b756,
                                     0x242070db,
                                     0xc1bdceee,
                                     0xf57c0faf,
                                     0x4787c62a,
                                     0xa8304613,
                                     0xfd469501,
                                     0x698098d8,
                                     0x8b44f7af,
                                     0xffff5bb1,
                                     0x895cd7be,
                                     0x6b901122,
                                     0xfd987193,
                                     0xa679438e,
                                     0x49b40821,
                                     0xf61e2562,
                                     0xc040b340,
                                     0x265e5a51,
                                     0xe9b6c7aa,
                                     0xd62f105d,
                                     0x02441453,
                                     0xd8a1e681,
                                     0xe7d3fbc8,
                                     0x21e1cde6,
                                     0xc33707d6,
                                     0xf4d50d87,
                                     0x455a14ed,
                                     0xa9e3e905,
                                     0xfcefa3f8,
                                     0x676f02d9,
                                     0x8d2a4c8a,
                                     0xfffa3942,
                                     0x8771f681,
                                     0x6d9d6122,
                                     0xfde5380c,
                                     0xa4beea44,
                                     0x4bdecfa9,
                                     0xf6bb4b60,
                                     0xbebfbc70,
                                     0x289b7ec6,
                                     0xeaa127fa,
                                     0xd4ef3085,
                                     0x04881d05,
                                     0xd9d4d039,
                                     0xe6db99e5,
                                     0x1fa27cf8,
                                     0xc4ac5665,
                                     0xf4292244,
                                     0x432aff97,
                                     0xab9423a7,
                                     0xfc93a039,
                                     0x655b59c3,
                                     0x8f0ccc92,
                                     0xffeff47d,
                                     0x85845dd1,
                                     0x6fa87e4f,
                                     0xfe2ce6e0,
                                     0xa3014314,
                                     0x4e0811a1,
                                     0xf7537e82,
                                     0xbd3af235,
                                     0x2ad7d2bb,
                                     0xeb86d391};
static const int g_Shifts[4][4] = {{7, 12, 17, 22}, {5, 9, 14, 20}, {4, 11, 16, 23}, {6, 10, 15, 21}};

Md5::Md5() : m_size(0)
{
    static const uint32_t start[4] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};
    memcpy(m_state, start, sizeof(m_state));
}

static uint32_t mix(int round, const uint32_t *s)
{
    switch (round)
    {
    case 0:
        return (s[1] & s[2]) | (~s[1] & s[3]);
    case 1:
        return (s[3] & s[1]) | (~s[3] & s[2]);
    case 2:
        return s[1] ^ s[2] ^ s[3];
    default:
        return s[2] ^ (s[1] | ~s[3]);
    }
}

void Md5::AddBlock(const uint8_t *block)
{
    static const int word_steps[4] = {1, 5, 3, 7};
    static const int word_starts[4] = {0, 1, 5, 0};
    uint32_t words[16];
    uint32_t s[4];
    memcpy(words, block, sizeof(words));
    memcpy(s, m_state, sizeof(s));
    for (int i = 0; i < 64; i++)
    {
        const int round = i / 16;
        const int shift = g_Shifts[round][i % 4];
        const uint32_t sum = s[0] + mix(round, s) + g_Sines[i] + words[(word_starts[round] + word_steps[round] * i) % 16];
        s[0] = s[3];
        s[3] = s[2];
        s[2] = s[1];
        s[1] += (sum << shift) | (sum >> (32 - shift));
    }
    for (int i = 0; i < 4; i++)
    {
        m_state[i] += s[i];
    }
}

void Md5::Add(const void *data, size_t size)
{
    const uint8_t *bytes = (const uint8_t *)data;
    while (size > 0)
    {
        const size_t used = (size_t)(m_size % BLOCK_SIZE);
        const size_t part = (size < BLOCK_SIZE - used) ? size : BLOCK_SIZE - used;
        memcpy(m_block + used, bytes, part);
        m_size += part;
        bytes += part;
        size -= part;
        if (used + part == BLOCK_SIZE)
        {
            AddBlock(m_block);
        }
    }
}

std::string Md5::Digest() const
{
    static const uint8_t padding[BLOCK_SIZE] = {0x80};
    static const size_t SIZE_OFFSET = 56;
    const uint64_t bits = m_size * 8;
    const size_t used = (size_t)(m_size % BLOCK_SIZE);
    Md5 whole = *this;
    whole.Add(padding, (used < SIZE_OFFSET) ? SIZE_OFFSET - used : BLOCK_SIZE + SIZE_OFFSET - used);
    whole.Add(&bits, sizeof(bits));
    return std::string((const char *)whole.m_state, sizeof(whole.m_state));
}

std::string Md5::HexDigest() const
{
    const std::string digest = Digest();
    std::string text;
    for (size_t i = 0; i < digest.size(); i++)
    {
        text += FormatText("%02x", (unsigned char)digest[i]);
    }
    return text;
}
