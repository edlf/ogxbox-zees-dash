#include "rar3_decoder.h"
#include "miniz.h"
#include <string.h>

static const unsigned int MAIN_CODES = 299;
static const unsigned int DISTANCE_CODES = 60;
static const unsigned int LOW_DISTANCE_CODES = 17;
static const unsigned int LENGTH_CODES = 28;

// Main codes past the 256 bytes
static const unsigned int CODE_END_OF_BLOCK = 256;
static const unsigned int CODE_FILTER = 257;
static const unsigned int CODE_LAST_MATCH = 258;
static const unsigned int CODE_RECENT_DISTANCE = 259;
static const unsigned int CODE_SHORT_MATCH = CODE_RECENT_DISTANCE + RecentDistances::COUNT;
static const unsigned int CODE_MATCH = 271;

// What follows the escape byte in text
static const int TEXT_NEW_TABLES = 0;
static const int TEXT_END_OF_FILE = 2;
static const int TEXT_FILTER = 3;
static const int TEXT_MATCH = 4;
static const int TEXT_REPEATED_BYTE = 5;

static const int DEFAULT_ESCAPE = 2;
static const uint32_t MEGABYTE = 1024 * 1024;

class TextSource : public PpmdSource
{
  public:
    explicit TextSource(RarInput &input) : m_input(input)
    {
    }
    unsigned char NextByte()
    {
        return (unsigned char)m_input.Read(8);
    }

  private:
    RarInput &m_input;
};

static uint32_t read_length(RarInput &input, unsigned int slot)
{
    if (slot < 8)
    {
        return slot;
    }
    const unsigned int extra_bits = slot / 4 - 1;
    return ((4 | (slot & 3)) << extra_bits) + input.Read(extra_bits);
}

Rar3Decoder::Rar3Decoder(size_t memory_max)
    : m_has_tables(false), m_last_length(0), m_last_low_distance(0), m_low_distance_repeats(0), m_memory_max(memory_max), m_is_text(false),
      m_escape(DEFAULT_ESCAPE), m_last_program(0)
{
    memset(m_lengths, 0, sizeof(m_lengths));
}

RarResult Rar3Decoder::Decode(RarInput &input, RarWindow &window)
{
    Step step = m_has_tables ? STEP_NEXT : ReadTables(input);
    while (step == STEP_NEXT && !input.IsPastEnd())
    {
        if (!window.HasRoom())
        {
            return window.IsStopped() ? RAR_STOPPED : RAR_DAMAGED;
        }
        step = m_is_text ? DecodeText(input, window) : DecodeMatches(input, window);
    }
    if (m_model.NeedsMoreMemory())
    {
        return RAR_NO_MEMORY;
    }
    return (step == STEP_DAMAGED || window.IsDamaged()) ? RAR_DAMAGED : RAR_DONE;
}

Rar3Decoder::Step Rar3Decoder::ReadTables(RarInput &input)
{
    m_has_tables = false;
    input.SkipToByte();
    m_is_text = (input.Peek() & 0x8000) != 0;
    if (m_is_text)
    {
        return StartText(input);
    }
    input.Skip(1);
    m_last_low_distance = 0;
    m_low_distance_repeats = 0;
    if (input.Read(1) == 0)
    {
        memset(m_lengths, 0, sizeof(m_lengths));
    }

    HuffmanTable packed;
    ReadLengthCodes(input, packed);
    unsigned int i = 0;
    while (i < ALL_CODES && !input.IsPastEnd())
    {
        const unsigned int code = packed.Decode(input);
        if (code < 16)
        {
            // Added to the last block's
            m_lengths[i] = (unsigned char)((m_lengths[i] + code) & 15);
            i++;
            continue;
        }
        const bool repeats_zero = code >= 18;
        unsigned int count = (code % 2 == 0) ? input.Read(3) + 3 : input.Read(7) + 11;
        const unsigned char value = (repeats_zero || i == 0) ? 0 : m_lengths[i - 1];
        while (count-- > 0 && i < ALL_CODES)
        {
            m_lengths[i++] = value;
        }
    }
    const unsigned char *next = m_lengths;
    m_main.Build(next, MAIN_CODES);
    next += MAIN_CODES;
    m_distances.Build(next, DISTANCE_CODES);
    next += DISTANCE_CODES;
    m_low_distances.Build(next, LOW_DISTANCE_CODES);
    next += LOW_DISTANCE_CODES;
    m_repeat_lengths.Build(next, LENGTH_CODES);
    m_has_tables = !input.IsPastEnd();
    return m_has_tables ? STEP_NEXT : STEP_DAMAGED;
}

Rar3Decoder::Step Rar3Decoder::StartText(RarInput &input)
{
    const unsigned int flags = input.Read(8);
    const bool starts_new = (flags & 0x20) != 0;
    const uint32_t megabytes = starts_new ? input.Read(8) + 1 : 0;
    if ((flags & 0x40) != 0)
    {
        m_escape = input.Read(8);
    }
    TextSource source(input);
    m_model.StartDecoder(source);
    if (starts_new)
    {
        const int packed_order = (flags & 0x1F) + 1;
        const int order = (packed_order > 16) ? 16 + (packed_order - 16) * 3 : packed_order;
        const uint32_t memory_max = (m_memory_max < 0xFFFFFFFF) ? (uint32_t)m_memory_max : 0xFFFFFFFF;
        if (order == 1 || !m_model.Allocate(megabytes * MEGABYTE, memory_max))
        {
            return STEP_DAMAGED;
        }
        m_model.Start(order);
    }
    return m_model.IsReady() ? STEP_NEXT : STEP_DAMAGED;
}

Rar3Decoder::Step Rar3Decoder::EndBlock(RarInput &input)
{
    if (input.Read(1) == 1)
    {
        return ReadTables(input);
    }
    // The next file may go on with this one's
    m_has_tables = input.Read(1) == 0;
    return STEP_END_OF_FILE;
}

Rar3Decoder::Step Rar3Decoder::DecodeMatches(RarInput &input, RarWindow &window)
{
    const unsigned int code = m_main.Decode(input);
    if (code < CODE_END_OF_BLOCK)
    {
        window.Put((unsigned char)code);
        return STEP_NEXT;
    }
    if (code >= CODE_SHORT_MATCH)
    {
        DecodeMatch(code, input, window);
        return STEP_NEXT;
    }
    if (code == CODE_END_OF_BLOCK)
    {
        return EndBlock(input);
    }
    if (code == CODE_FILTER)
    {
        return ReadFilter(input, window) ? STEP_NEXT : STEP_DAMAGED;
    }
    RepeatMatch(code, input, window);
    return STEP_NEXT;
}

void Rar3Decoder::RepeatMatch(unsigned int code, RarInput &input, RarWindow &window)
{
    if (code == CODE_LAST_MATCH)
    {
        if (m_last_length != 0)
        {
            window.Copy(m_last_length, m_recent.Last());
        }
        return;
    }
    const uint32_t distance = m_recent.Use(code - CODE_RECENT_DISTANCE);
    m_last_length = 2 + read_length(input, m_repeat_lengths.Decode(input));
    window.Copy(m_last_length, distance);
}

void Rar3Decoder::DecodeMatch(unsigned int code, RarInput &input, RarWindow &window)
{
    static const unsigned char short_distances[] = {0, 4, 8, 16, 32, 64, 128, 192};
    static const unsigned char short_distance_bits[] = {2, 2, 3, 4, 5, 6, 6, 6};
    uint32_t distance;
    if (code < CODE_MATCH)
    {
        const unsigned int slot = code - CODE_SHORT_MATCH;
        distance = 1 + short_distances[slot] + input.Read(short_distance_bits[slot]);
        m_last_length = 2;
    }
    else
    {
        m_last_length = 3 + read_length(input, code - CODE_MATCH);
        distance = ReadDistance(input);
        // Longer distances only pay off for longer matches
        m_last_length += (distance >= 0x2000 ? 1 : 0) + (distance >= 0x40000 ? 1 : 0);
    }
    m_recent.Add(distance);
    window.Copy(m_last_length, distance);
}

uint32_t Rar3Decoder::ReadDistance(RarInput &input)
{
    const unsigned int slot = m_distances.Decode(input);
    if (slot < 4)
    {
        return 1 + slot;
    }
    // Two per number of bits, up to 16 bits; then 14 of 16 and 12 of 18
    const unsigned int first_of_16 = 34;
    const unsigned int first_of_18 = 48;
    unsigned int extra_bits = slot / 2 - 1;
    uint32_t distance = 1 + ((uint32_t)(2 | (slot & 1)) << extra_bits);
    if (slot >= first_of_18)
    {
        extra_bits = 18;
        distance = 1 + 0x100000 + ((slot - first_of_18) << extra_bits);
    }
    else if (slot >= first_of_16)
    {
        extra_bits = 16;
        distance = 1 + 0x20000 + ((slot - first_of_16) << extra_bits);
    }
    if (extra_bits < 4)
    {
        return distance + input.Read(extra_bits);
    }
    if (extra_bits > 4)
    {
        distance += input.Read(extra_bits - 4) << 4;
    }
    if (m_low_distance_repeats > 0)
    {
        m_low_distance_repeats--;
        return distance + m_last_low_distance;
    }
    const unsigned int low = m_low_distances.Decode(input);
    if (low == 16)
    {
        m_low_distance_repeats = 15;
        return distance + m_last_low_distance;
    }
    m_last_low_distance = low;
    return distance + low;
}

// In a filter's definition, which is packed like everything else
unsigned int Rar3Decoder::ReadPackedByte(RarInput &input)
{
    if (!m_is_text)
    {
        return input.Read(8);
    }
    TextSource source(input);
    const int byte = m_model.Decode(source);
    return (byte == PpmdModel::DAMAGED) ? 0 : byte;
}

Rar3Decoder::Step Rar3Decoder::DecodeText(RarInput &input, RarWindow &window)
{
    TextSource source(input);
    int byte = m_model.Decode(source);
    if (byte != m_escape)
    {
        if (byte == PpmdModel::DAMAGED)
        {
            return STEP_DAMAGED;
        }
        window.Put((unsigned char)byte);
        return STEP_NEXT;
    }
    byte = m_model.Decode(source);
    switch (byte)
    {
    case PpmdModel::DAMAGED:
        return STEP_DAMAGED;
    case TEXT_NEW_TABLES:
        return ReadTables(input);
    case TEXT_END_OF_FILE:
        return STEP_END_OF_FILE;
    case TEXT_FILTER:
        return ReadFilter(input, window) ? STEP_NEXT : STEP_DAMAGED;
    case TEXT_MATCH: {
        uint32_t distance = ReadPackedByte(input) << 16;
        distance |= ReadPackedByte(input) << 8;
        distance |= ReadPackedByte(input);
        window.Copy(ReadPackedByte(input) + 32, distance + 2);
        return STEP_NEXT;
    }
    case TEXT_REPEATED_BYTE:
        window.Copy(ReadPackedByte(input) + 4, 1);
        return STEP_NEXT;
    default:
        window.Put((unsigned char)m_escape);
        return STEP_NEXT;
    }
}

// Reads the numbers of a filter's definition
class DefinitionReader
{
  public:
    explicit DefinitionReader(const std::vector<unsigned char> &data) : m_data(data), m_position(0)
    {
    }

    uint32_t Bits(unsigned int count)
    {
        uint32_t value = 0;
        for (unsigned int i = 0; i < count; i++)
        {
            const size_t byte = m_position / 8;
            const unsigned int bit = (byte < m_data.size()) ? m_data[byte] >> (7 - m_position % 8) & 1 : 0;
            value = value << 1 | bit;
            m_position++;
        }
        return value;
    }

    uint32_t Number()
    {
        const uint32_t kind = Bits(2);
        if (kind == 0)
        {
            return Bits(4);
        }
        if (kind != 1)
        {
            return Bits(kind == 2 ? 16 : 32);
        }
        const uint32_t high = Bits(4);
        const uint32_t low = Bits(4);
        return (high != 0) ? high << 4 | low : 0xFFFFFF00 | low << 4 | Bits(4);
    }

  private:
    const std::vector<unsigned char> &m_data;
    size_t m_position;
};

bool Rar3Decoder::ReadFilter(RarInput &input, RarWindow &window)
{
    const unsigned int flags = ReadPackedByte(input);
    size_t size = (flags & 7) + 1;
    if (size == 7)
    {
        size = ReadPackedByte(input) + 7;
    }
    else if (size == 8)
    {
        size = ReadPackedByte(input) << 8;
        size |= ReadPackedByte(input);
    }
    std::vector<unsigned char> definition(size);
    for (size_t i = 0; i < size && !input.IsPastEnd(); i++)
    {
        definition[i] = (unsigned char)ReadPackedByte(input);
    }
    return AddFilter(flags, definition, window);
}

// The filter a program does, or false if WinRAR never wrote it
static bool identify_program(const std::vector<unsigned char> &program, RarFilterKind &kind)
{
    static const struct
    {
        size_t size;
        uint32_t crc;
        RarFilterKind kind;
    } known[] = {
        {53, 0xAD576887, RAR_FILTER_X86_CALLS},
        {57, 0x3CD7E57E, RAR_FILTER_X86_CALLS_AND_JUMPS},
        {120, 0x3769893F, RAR_FILTER_ITANIUM_CALLS},
        {29, 0x0E06077D, RAR_FILTER_DELTA},
        {149, 0x1C2C5DC8, RAR_FILTER_PICTURE},
        {216, 0xBC85E701, RAR_FILTER_SOUND},
    };
    if (program.empty())
    {
        return false;
    }
    const uint32_t crc = (uint32_t)mz_crc32(MZ_CRC32_INIT, &program[0], program.size());
    for (size_t i = 0; i < sizeof(known) / sizeof(known[0]); i++)
    {
        if (known[i].size == program.size() && known[i].crc == crc)
        {
            kind = known[i].kind;
            return true;
        }
    }
    return false;
}

static bool has_valid_settings(const RarFilter &filter)
{
    static const uint32_t channels_max = 1024;
    switch (filter.kind)
    {
    case RAR_FILTER_DELTA:
    case RAR_FILTER_SOUND:
        return filter.channels > 0 && filter.channels <= channels_max;
    case RAR_FILTER_PICTURE:
        return filter.row_length <= filter.length && filter.red_offset <= 2;
    default:
        return true;
    }
}

bool Rar3Decoder::AddFilter(unsigned int flags, const std::vector<unsigned char> &definition, RarWindow &window)
{
    DefinitionReader reader(definition);
    size_t index = m_last_program;
    if ((flags & 0x80) != 0)
    {
        const uint32_t number = reader.Number();
        if (number == 0)
        {
            m_programs.clear();
        }
        index = (number == 0) ? 0 : number - 1;
    }
    if (index > m_programs.size())
    {
        return false;
    }
    m_last_program = index;
    const bool is_new = index == m_programs.size();
    const uint32_t start = reader.Number() + ((flags & 0x40) != 0 ? 258 : 0);
    uint32_t length = is_new ? 0 : m_programs[index].length;
    if ((flags & 0x20) != 0)
    {
        length = reader.Number();
    }
    uint32_t registers[7] = {0};
    if ((flags & 0x10) != 0)
    {
        const uint32_t given = reader.Bits(7);
        for (int i = 0; i < 7; i++)
        {
            registers[i] = (given & (1 << i)) ? reader.Number() : 0;
        }
    }
    if (is_new)
    {
        std::vector<unsigned char> code(reader.Number() & 0xFFFF);
        for (size_t i = 0; i < code.size(); i++)
        {
            code[i] = (unsigned char)reader.Bits(8);
        }
        Program program = {RAR_FILTER_DELTA, 0};
        if (!identify_program(code, program.kind))
        {
            return false;
        }
        m_programs.push_back(program);
    }
    m_programs[index].length = length;

    RarFilter filter = {m_programs[index].kind, window.Unpacked() + start, length, registers[0], 0, registers[1]};
    if (filter.kind == RAR_FILTER_PICTURE)
    {
        filter.row_length = registers[0] - 3; // Under 3 it's too large
    }
    if (!has_valid_settings(filter))
    {
        return false;
    }
    window.AddFilter(filter);
    return true;
}
