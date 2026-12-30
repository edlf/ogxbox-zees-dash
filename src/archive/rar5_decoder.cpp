#include "rar5_decoder.h"

static const unsigned int MAIN_CODES = 306;
static const unsigned int DISTANCE_CODES = 64;
static const unsigned int LOW_DISTANCE_CODES = 16;
static const unsigned int LENGTH_CODES = 44;
static const unsigned int ALL_CODES = MAIN_CODES + DISTANCE_CODES + LOW_DISTANCE_CODES + LENGTH_CODES;

// Main codes past the 256 bytes
static const unsigned int CODE_FILTER = 256;
static const unsigned int CODE_LAST_MATCH = 257;
static const unsigned int CODE_RECENT_DISTANCE = 258;
static const unsigned int CODE_MATCH = CODE_RECENT_DISTANCE + RecentDistances::COUNT;

static const uint32_t FILTER_LENGTH_MAX = 0x400000;

static uint32_t read_length(RarInput &input, unsigned int slot)
{
    if (slot < 8)
    {
        return 2 + slot;
    }
    const unsigned int extra_bits = slot / 4 - 1;
    return 2 + ((4 | (slot & 3)) << extra_bits) + input.Read(extra_bits);
}

Rar5Decoder::Rar5Decoder() : m_last_length(0)
{
}

RarResult Rar5Decoder::Decode(RarInput &input, RarWindow &window)
{
    Block block = {0, false};
    while (!block.is_last)
    {
        if (!ReadBlockHeader(input, block))
        {
            return RAR_DAMAGED;
        }
        const uint32_t start = input.BitsRead();
        while (input.BitsRead() - start < block.bits)
        {
            if (!window.HasRoom())
            {
                return window.IsStopped() ? RAR_STOPPED : RAR_DAMAGED;
            }
            DecodeSymbol(input, window);
        }
        if (input.IsPastEnd() || window.IsDamaged())
        {
            return RAR_DAMAGED;
        }
    }
    return RAR_DONE;
}

bool Rar5Decoder::ReadBlockHeader(RarInput &input, Block &block)
{
    input.SkipToByte();
    const unsigned int flags = input.Read(8);
    const unsigned int checksum = input.Read(8);
    const unsigned int size_bytes = ((flags >> 3) & 3) + 1;
    unsigned int sum = 0x5A ^ flags;
    uint32_t size = 0;
    for (unsigned int i = 0; i < size_bytes; i++)
    {
        const unsigned int byte = input.Read(8);
        sum ^= byte;
        size |= byte << (8 * i);
    }
    if (size_bytes > 3 || sum != checksum || size == 0)
    {
        return false;
    }
    const unsigned int last_byte_bits = (flags & 7) + 1;
    block.bits = (size - 1) * 8 + last_byte_bits;
    block.is_last = (flags & 0x40) != 0;
    if ((flags & 0x80) != 0)
    {
        const uint32_t start = input.BitsRead();
        ReadTables(input);
        const uint32_t used = input.BitsRead() - start;
        block.bits = (block.bits > used) ? block.bits - used : 0;
    }
    return true;
}

void Rar5Decoder::ReadTables(RarInput &input)
{
    HuffmanTable packed;
    ReadLengthCodes(input, packed);
    unsigned char lengths[ALL_CODES] = {0};
    unsigned int i = 0;
    while (i < ALL_CODES && !input.IsPastEnd())
    {
        const unsigned int code = packed.Decode(input);
        if (code < 16)
        {
            lengths[i++] = (unsigned char)code;
            continue;
        }
        const bool repeats_zero = code >= 18;
        unsigned int count = (code % 2 == 0) ? input.Read(3) + 3 : input.Read(7) + 11;
        const unsigned char value = (repeats_zero || i == 0) ? 0 : lengths[i - 1];
        while (count-- > 0 && i < ALL_CODES)
        {
            lengths[i++] = value;
        }
    }
    const unsigned char *next = lengths;
    m_main.Build(next, MAIN_CODES);
    next += MAIN_CODES;
    m_distances.Build(next, DISTANCE_CODES);
    next += DISTANCE_CODES;
    m_low_distances.Build(next, LOW_DISTANCE_CODES);
    next += LOW_DISTANCE_CODES;
    m_repeat_lengths.Build(next, LENGTH_CODES);
}

void Rar5Decoder::DecodeSymbol(RarInput &input, RarWindow &window)
{
    const unsigned int code = m_main.Decode(input);
    if (code < CODE_FILTER)
    {
        window.Put((unsigned char)code);
    }
    else if (code >= CODE_MATCH)
    {
        uint32_t length = read_length(input, code - CODE_MATCH);
        const uint32_t distance = ReadDistance(input);
        // Longer distances only pay off for longer matches
        length += (distance > 0x100 ? 1 : 0) + (distance > 0x2000 ? 1 : 0) + (distance > 0x40000 ? 1 : 0);
        m_recent.Add(distance);
        m_last_length = length;
        window.Copy(length, distance);
    }
    else if (code == CODE_FILTER)
    {
        ReadFilter(input, window);
    }
    else if (code == CODE_LAST_MATCH)
    {
        if (m_last_length != 0)
        {
            window.Copy(m_last_length, m_recent.Last());
        }
    }
    else
    {
        const uint32_t distance = m_recent.Use(code - CODE_RECENT_DISTANCE);
        m_last_length = read_length(input, m_repeat_lengths.Decode(input));
        window.Copy(m_last_length, distance);
    }
}

uint32_t Rar5Decoder::ReadDistance(RarInput &input)
{
    const unsigned int slot = m_distances.Decode(input);
    if (slot < 4)
    {
        return 1 + slot;
    }
    const unsigned int extra_bits = slot / 2 - 1;
    uint32_t distance = 1 + ((uint32_t)(2 | (slot & 1)) << extra_bits);
    if (extra_bits < 4)
    {
        return distance + input.Read(extra_bits);
    }
    if (extra_bits > 4)
    {
        distance += input.ReadLong(extra_bits - 4) << 4;
    }
    return distance + m_low_distances.Decode(input);
}

static uint32_t read_filter_number(RarInput &input)
{
    const unsigned int bytes = input.Read(2) + 1;
    uint32_t number = 0;
    for (unsigned int i = 0; i < bytes; i++)
    {
        number |= input.Read(8) << (8 * i);
    }
    return number;
}

void Rar5Decoder::ReadFilter(RarInput &input, RarWindow &window)
{
    static const RarFilterKind kinds[] = {RAR_FILTER_DELTA, RAR_FILTER_X86_CALLS, RAR_FILTER_X86_CALLS_AND_JUMPS, RAR_FILTER_ARM_CALLS};
    RarFilter filter = {RAR_FILTER_DELTA, 0, 0, 0, 0, 0};
    filter.start = window.Unpacked() + read_filter_number(input);
    filter.length = read_filter_number(input);
    const unsigned int kind = input.Read(3);
    if (kind >= sizeof(kinds) / sizeof(kinds[0]) || filter.length > FILTER_LENGTH_MAX)
    {
        return; // Its checksum will be wrong
    }
    filter.kind = kinds[kind];
    if (filter.kind == RAR_FILTER_DELTA)
    {
        filter.channels = input.Read(5) + 1;
    }
    window.AddFilter(filter);
}
