#include "rar_filters.h"
#include <stdlib.h>

static const uint32_t CALL_FILE_SIZE = 0x1000000;
static const uint32_t SIGN_BIT = 0x80000000;

typedef std::vector<unsigned char> Block;

static uint32_t get_dword(const unsigned char *data)
{
    return data[0] | (uint32_t)data[1] << 8 | (uint32_t)data[2] << 16 | (uint32_t)data[3] << 24;
}

static void put_dword(unsigned char *data, uint32_t value)
{
    data[0] = (unsigned char)value;
    data[1] = (unsigned char)(value >> 8);
    data[2] = (unsigned char)(value >> 16);
    data[3] = (unsigned char)(value >> 24);
}

static void undo_delta(const RarFilter &filter, Block &block)
{
    const Block packed = block;
    size_t source = 0;
    for (size_t channel = 0; channel < filter.channels; channel++)
    {
        unsigned char previous = 0;
        for (size_t i = channel; i < block.size(); i += filter.channels)
        {
            previous = (unsigned char)(previous - packed[source++]);
            block[i] = previous;
        }
    }
}

// Calls were made absolute
static void undo_x86_calls(uint32_t file_offset, bool jumps_too, Block &block)
{
    size_t position = 0;
    while (position + 4 < block.size())
    {
        const unsigned char opcode = block[position++];
        if (opcode != 0xE8 && !(jumps_too && opcode == 0xE9))
        {
            continue;
        }
        const uint32_t offset = (uint32_t)(position + file_offset) % CALL_FILE_SIZE;
        const uint32_t address = get_dword(&block[position]);
        if ((address & SIGN_BIT) != 0)
        {
            if (((address + offset) & SIGN_BIT) == 0)
            {
                put_dword(&block[position], address + CALL_FILE_SIZE);
            }
        }
        else if (((address - CALL_FILE_SIZE) & SIGN_BIT) != 0)
        {
            put_dword(&block[position], address - offset);
        }
        position += 4;
    }
}

static void undo_arm_calls(uint32_t file_offset, Block &block)
{
    for (size_t position = 0; position + 3 < block.size(); position += 4)
    {
        unsigned char *instruction = &block[position];
        if (instruction[3] == 0xEB)
        {
            const uint32_t opcode = get_dword(instruction);
            const uint32_t target = (opcode - (uint32_t)(file_offset + position) / 4) & 0xFFFFFF;
            put_dword(instruction, (opcode & 0xFF000000) | target);
        }
    }
}

// An instruction's bits don't start at a byte
static uint32_t get_itanium_bits(const unsigned char *bundle, unsigned int start, unsigned int count)
{
    return (get_dword(bundle + start / 8) >> (start & 7)) & (0xFFFFFFFF >> (32 - count));
}

static void set_itanium_bits(unsigned char *bundle, unsigned int start, uint32_t value)
{
    const unsigned int count = 20;
    const uint32_t mask = (0xFFFFFFFF >> (32 - count)) << (start & 7);
    unsigned char *place = bundle + start / 8;
    put_dword(place, (get_dword(place) & ~mask) | ((value << (start & 7)) & mask));
}

static void undo_itanium_calls(uint32_t file_offset, Block &block)
{
    static const unsigned char branch_slots[16] = {4, 4, 6, 6, 0, 0, 7, 7, 4, 4, 0, 0, 4, 4, 0, 0};
    uint32_t bundle_number = file_offset / 16;
    for (size_t position = 0; position + 21 < block.size(); position += 16)
    {
        unsigned char *bundle = &block[position];
        const int layout = (bundle[0] & 0x1F) - 0x10;
        const unsigned int slots = (layout >= 0) ? branch_slots[layout] : 0;
        for (unsigned int slot = 0; slot < 3; slot++)
        {
            const unsigned int start = slot * 41 + 5;
            if ((slots & (1 << slot)) != 0 && get_itanium_bits(bundle, start + 37, 4) == 5)
            {
                const uint32_t target = get_itanium_bits(bundle, start + 13, 20);
                set_itanium_bits(bundle, start + 13, (target - bundle_number) & 0xFFFFF);
            }
        }
        bundle_number++;
    }
}

// The nearest of left, above and above left to left + above - above left
static unsigned int predict_color(unsigned int left, unsigned int above, unsigned int above_left)
{
    const int predicted = (int)(left + above - above_left);
    const int from_left = abs(predicted - (int)left);
    const int from_above = abs(predicted - (int)above);
    const int from_above_left = abs(predicted - (int)above_left);
    if (from_left <= from_above && from_left <= from_above_left)
    {
        return left;
    }
    return (from_above <= from_above_left) ? above : above_left;
}

static void undo_picture(const RarFilter &filter, Block &block)
{
    const size_t colors = 3;
    const Block packed = block;
    const size_t row_length = filter.row_length;
    size_t source = 0;
    for (size_t color = 0; color < colors; color++)
    {
        unsigned int left = 0;
        for (size_t i = color; i < block.size(); i += colors)
        {
            const bool has_row_above = i >= row_length + colors;
            const unsigned int predicted = has_row_above ? predict_color(left, block[i - row_length], block[i - row_length - colors]) : left;
            left = (predicted - packed[source++]) & 0xFF;
            block[i] = (unsigned char)left;
        }
    }
    for (size_t i = filter.red_offset; i + 2 < block.size(); i += colors)
    {
        block[i] = (unsigned char)(block[i] + block[i + 1]);
        block[i + 2] = (unsigned char)(block[i + 2] + block[i + 1]);
    }
}

// Predicts a channel's next sample from its last ones, and every 32 samples
// adjusts how
class SoundPredictor
{
  public:
    SoundPredictor() : m_previous(0), m_last_change(0), m_count(0)
    {
        for (int i = 0; i < CHOICES; i++)
        {
            m_errors[i] = 0;
        }
        for (int i = 0; i < DELTAS; i++)
        {
            m_deltas[i] = 0;
            m_weights[i] = 0;
        }
    }

    unsigned char Next(unsigned char packed)
    {
        m_deltas[2] = m_deltas[1];
        m_deltas[1] = m_last_change - m_deltas[0];
        m_deltas[0] = m_last_change;
        int predicted = 8 * m_previous;
        for (int i = 0; i < DELTAS; i++)
        {
            predicted += m_weights[i] * m_deltas[i];
        }
        const unsigned char sample = (unsigned char)((predicted >> 3) - packed);
        m_last_change = (signed char)(sample - m_previous);
        m_previous = sample;
        AddErrors((signed char)packed * 8);
        if (m_count++ % 32 == 0)
        {
            Adjust();
        }
        return sample;
    }

  private:
    static const int DELTAS = 3;
    static const int CHOICES = 1 + 2 * DELTAS;
    static const int WEIGHT_MAX = 16;

    // Of each way the weights could have been
    void AddErrors(int error)
    {
        m_errors[0] += abs(error);
        for (int i = 0; i < DELTAS; i++)
        {
            m_errors[1 + 2 * i] += abs(error - m_deltas[i]);
            m_errors[2 + 2 * i] += abs(error + m_deltas[i]);
        }
    }

    void Adjust()
    {
        int best = 0;
        for (int i = 1; i < CHOICES; i++)
        {
            best = (m_errors[i] < m_errors[best]) ? i : best;
        }
        for (int i = 0; i < CHOICES; i++)
        {
            m_errors[i] = 0;
        }
        if (best == 0)
        {
            return;
        }
        int &weight = m_weights[(best - 1) / 2];
        if (best % 2 == 1)
        {
            weight -= (weight >= -WEIGHT_MAX) ? 1 : 0;
        }
        else
        {
            weight += (weight < WEIGHT_MAX) ? 1 : 0;
        }
    }

    int m_previous;
    int m_last_change;
    unsigned int m_count;
    int m_deltas[DELTAS];
    int m_weights[DELTAS];
    int m_errors[CHOICES];
};

static void undo_sound(const RarFilter &filter, Block &block)
{
    const Block packed = block;
    size_t source = 0;
    for (size_t channel = 0; channel < filter.channels; channel++)
    {
        SoundPredictor predictor;
        for (size_t i = channel; i < block.size(); i += filter.channels)
        {
            block[i] = predictor.Next(packed[source++]);
        }
    }
}

void UndoRarFilter(const RarFilter &filter, uint32_t file_offset, std::vector<unsigned char> &block)
{
    switch (filter.kind)
    {
    case RAR_FILTER_DELTA:
        undo_delta(filter, block);
        break;
    case RAR_FILTER_X86_CALLS:
        undo_x86_calls(file_offset, false, block);
        break;
    case RAR_FILTER_X86_CALLS_AND_JUMPS:
        undo_x86_calls(file_offset, true, block);
        break;
    case RAR_FILTER_ARM_CALLS:
        undo_arm_calls(file_offset, block);
        break;
    case RAR_FILTER_ITANIUM_CALLS:
        undo_itanium_calls(file_offset, block);
        break;
    case RAR_FILTER_PICTURE:
        undo_picture(filter, block);
        break;
    case RAR_FILTER_SOUND:
        undo_sound(filter, block);
        break;
    }
}
