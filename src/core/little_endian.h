#ifndef LITTLE_ENDIAN_H_
#define LITTLE_ENDIAN_H_

// Numbers as discs store them, lowest byte first. No XDK headers.

inline unsigned int ReadLittle16(const unsigned char *bytes)
{
    return bytes[0] | (bytes[1] << 8);
}

inline unsigned int ReadLittle32(const unsigned char *bytes)
{
    return ReadLittle16(bytes) | (ReadLittle16(bytes + 2) << 16);
}

inline unsigned long long ReadLittle64(const unsigned char *bytes)
{
    return ReadLittle32(bytes) | ((unsigned long long)ReadLittle32(bytes + 4) << 32);
}

inline void WriteLittle32(unsigned char *bytes, unsigned int value)
{
    for (int i = 0; i < 4; i++)
    {
        bytes[i] = (unsigned char)(value >> (8 * i));
    }
}

#endif // LITTLE_ENDIAN_H_
