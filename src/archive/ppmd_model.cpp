#include "ppmd_model.h"
#include <string.h>

static const unsigned int FREQUENCY_MAX = 124;
static const unsigned int PERIOD_BITS = 7;
static const unsigned int INTERVAL = 1 << 7;
static const unsigned int PROBABILITY_BITS = 14;
static const unsigned int PROBABILITY_ONE = 1 << PROBABILITY_BITS;
static const unsigned int BLOCK_UNITS_MAX = 128;
static const int JOIN_INTERVAL = 255;
static const uint32_t RANGE_TOP = 1 << 24;
static const uint32_t RANGE_BOTTOM = 1 << 15;
static const uint32_t MEGABYTE = 1024 * 1024;

static unsigned int probability_step(unsigned int probability)
{
    return (probability + (1 << (PERIOD_BITS - 2))) >> PERIOD_BITS;
}

// Letters and the like behave differently from control characters and digits
static unsigned int high_bits_flag(unsigned char value)
{
    return (value >= 0x40) ? 8 : 0;
}

PpmdModel::PpmdModel()
    : m_size(0), m_is_smaller(false), m_needs_more_memory(false), m_damaged(false), m_text(0), m_units_start(0), m_low_unit(0), m_high_unit(0), m_join_count(0),
      m_max_order(0), m_order_fall(0), m_run_length(0), m_first_run_length(0), m_previous_success(0), m_high_bits_flag(0), m_first_escape(0), m_context(NULL),
      m_longest_context(NULL), m_found(NULL), m_mask(0), m_range(0), m_code(0), m_low(0)
{
    unsigned int units = 0;
    for (int i = 0; i < BLOCK_SIZES; i++)
    {
        const unsigned int step = (i >= 12) ? 4 : i / 4 + 1;
        for (unsigned int j = 0; j < step; j++)
        {
            m_units_to_index[units++] = (unsigned char)i;
        }
        m_index_to_units[i] = (unsigned char)units;
    }

    // Contexts of similar size share their estimates
    int group = 3;
    int group_left = 1;
    for (int count = 0; count < 256; count++)
    {
        m_count_to_only[count] = (unsigned char)(count == 0 ? 0 : count == 1 ? 2 : count < 11 ? 4 : 6);
        if (count < 3)
        {
            m_count_to_escape[count] = (unsigned char)count;
            continue;
        }
        m_count_to_escape[count] = (unsigned char)group;
        if (--group_left == 0)
        {
            group++;
            group_left = group - 2;
        }
    }
    memset(m_masked, 0, sizeof(m_masked));
}

bool PpmdModel::Allocate(uint32_t packer_size, uint32_t size_max)
{
    uint32_t size = packer_size;
    m_max_order = 0;
    if (m_memory.Data() != NULL && m_size == packer_size)
    {
        return true;
    }
    if (size > size_max)
    {
        size = size_max / MEGABYTE * MEGABYTE;
    }
    // One more unit, which ends the free blocks' list
    while (size >= MEGABYTE && !m_memory.Allocate(size + UNIT))
    {
        size -= MEGABYTE;
    }
    m_size = size;
    m_is_smaller = size < packer_size;
    return size >= MEGABYTE;
}

void PpmdModel::Start(int max_order)
{
    m_max_order = max_order;
    m_needs_more_memory = false;
    m_damaged = false;
    Restart();
    m_no_estimate.shift = PERIOD_BITS;
    m_no_estimate.sum = 0;
    m_no_estimate.count = 64;
}

void PpmdModel::StartDecoder(PpmdSource &source)
{
    m_low = 0;
    m_range = 0xFFFFFFFF;
    m_code = 0;
    for (int i = 0; i < 4; i++)
    {
        m_code = m_code << 8 | source.NextByte();
    }
}

void PpmdModel::InsertFree(Ref block, int size_index)
{
    *At<Ref>(block) = m_free[size_index];
    m_free[size_index] = block;
}

PpmdModel::Ref PpmdModel::RemoveFree(int size_index)
{
    const Ref block = m_free[size_index];
    m_free[size_index] = *At<Ref>(block);
    return block;
}

// units may not be a size that blocks have
void PpmdModel::InsertRest(Ref block, unsigned int units)
{
    int index = SizeIndex(units);
    if (m_index_to_units[index] != units)
    {
        const unsigned int smaller = m_index_to_units[--index];
        InsertFree(block + smaller * UNIT, SizeIndex(units - smaller));
    }
    InsertFree(block, index);
}

void PpmdModel::SplitBlock(Ref block, int old_index, int new_index)
{
    const unsigned int kept = m_index_to_units[new_index];
    InsertRest(block + kept * UNIT, m_index_to_units[old_index] - kept);
}

void PpmdModel::JoinFreeBlocks()
{
    const Ref head = m_size;
    Ref block = head;
    m_join_count = JOIN_INTERVAL;
    for (int i = 0; i < BLOCK_SIZES; i++)
    {
        Ref next = m_free[i];
        m_free[i] = 0;
        while (next != 0)
        {
            FreeBlock *free_block = At<FreeBlock>(next);
            const Ref after = *At<Ref>(next);
            free_block->next = block;
            At<FreeBlock>(block)->previous = next;
            free_block->in_use = 0;
            free_block->units = m_index_to_units[i];
            block = next;
            next = after;
        }
    }
    At<FreeBlock>(head)->in_use = 1;
    At<FreeBlock>(head)->next = block;
    At<FreeBlock>(block)->previous = head;
    if (m_low_unit != m_high_unit)
    {
        At<FreeBlock>(m_low_unit)->in_use = 1;
    }

    for (; block != head; block = At<FreeBlock>(block)->next)
    {
        FreeBlock *first = At<FreeBlock>(block);
        const FreeBlock *second = At<FreeBlock>(block + first->units * UNIT);
        while (second->in_use == 0 && first->units + second->units < 0x10000)
        {
            At<FreeBlock>(second->previous)->next = second->next;
            At<FreeBlock>(second->next)->previous = second->previous;
            first->units = (uint16_t)(first->units + second->units);
            second = At<FreeBlock>(block + first->units * UNIT);
        }
    }

    block = At<FreeBlock>(head)->next;
    while (block != head)
    {
        const Ref next = At<FreeBlock>(block)->next;
        unsigned int units = At<FreeBlock>(block)->units;
        while (units > BLOCK_UNITS_MAX)
        {
            InsertFree(block, BLOCK_SIZES - 1);
            block += BLOCK_UNITS_MAX * UNIT;
            units -= BLOCK_UNITS_MAX;
        }
        InsertRest(block, units);
        block = next;
    }
}

// Once the untouched memory is used up. 0 if there is none left.
PpmdModel::Ref PpmdModel::AllocateRarely(int size_index)
{
    // From here on the packer's larger memory would have made a difference
    m_needs_more_memory = m_needs_more_memory || m_is_smaller;
    if (m_join_count == 0)
    {
        JoinFreeBlocks();
        if (m_free[size_index] != 0)
        {
            return RemoveFree(size_index);
        }
    }
    int larger = size_index + 1;
    while (larger < BLOCK_SIZES && m_free[larger] == 0)
    {
        larger++;
    }
    if (larger == BLOCK_SIZES)
    {
        const uint32_t size = m_index_to_units[size_index] * UNIT;
        m_join_count--;
        if (m_units_start - m_text <= size)
        {
            return 0;
        }
        m_units_start -= size;
        return m_units_start;
    }
    const Ref block = RemoveFree(larger);
    SplitBlock(block, larger, size_index);
    return block;
}

PpmdModel::Ref PpmdModel::AllocateUnits(int size_index)
{
    if (m_free[size_index] != 0)
    {
        return RemoveFree(size_index);
    }
    const uint32_t size = m_index_to_units[size_index] * UNIT;
    if (size > m_high_unit - m_low_unit)
    {
        return AllocateRarely(size_index);
    }
    const Ref block = m_low_unit;
    m_low_unit += size;
    return block;
}

PpmdModel::Ref PpmdModel::AllocateContext()
{
    if (m_high_unit != m_low_unit)
    {
        m_high_unit -= UNIT;
        return m_high_unit;
    }
    return (m_free[0] != 0) ? RemoveFree(0) : AllocateRarely(0);
}

PpmdModel::Ref PpmdModel::ShrinkBlock(Ref block, unsigned int old_units, unsigned int new_units)
{
    const int old_index = SizeIndex(old_units);
    const int new_index = SizeIndex(new_units);
    if (old_index == new_index)
    {
        return block;
    }
    if (m_free[new_index] != 0)
    {
        const Ref smaller = RemoveFree(new_index);
        memcpy(At<char>(smaller), At<char>(block), new_units * UNIT);
        InsertFree(block, old_index);
        return smaller;
    }
    SplitBlock(block, old_index, new_index);
    return block;
}

void PpmdModel::Restart()
{
    static const uint16_t first_escapes[8] = {0x3CDD, 0x1F3F, 0x59BF, 0x48F3, 0x64A1, 0x5ABC, 0x6632, 0x6051};

    memset(m_free, 0, sizeof(m_free));
    m_text = 0;
    m_high_unit = m_size;
    m_units_start = m_size - m_size / 8 / UNIT * 7 * UNIT;
    m_low_unit = m_units_start;
    m_join_count = 0;

    m_order_fall = m_max_order;
    m_first_run_length = -((m_max_order < 12) ? m_max_order : 12) - 1;
    m_run_length = m_first_run_length;
    m_previous_success = 0;

    m_context = At<Context>(AllocateContext());
    m_longest_context = m_context;
    m_context->shorter = 0;
    m_context->symbols = 256;
    m_context->frequency_sum = 256 + 1;
    m_context->symbol_list = AllocateUnits(SizeIndex(256 / 2));
    m_found = SymbolsOf(m_context);
    for (int i = 0; i < 256; i++)
    {
        m_found[i].value = (unsigned char)i;
        m_found[i].frequency = 1;
        SetSuccessor(m_found[i], 0);
    }

    for (int frequency = 0; frequency < 128; frequency++)
    {
        for (int i = 0; i < 64; i++)
        {
            m_only_symbol[frequency][i] = (uint16_t)(PROBABILITY_ONE - first_escapes[i % 8] / (frequency + 2));
        }
    }
    for (int group = 0; group < 25; group++)
    {
        for (int i = 0; i < 16; i++)
        {
            EscapeEstimate &estimate = m_escapes[group][i];
            estimate.shift = PERIOD_BITS - 4;
            estimate.sum = (uint16_t)((5 * group + 10) << estimate.shift);
            estimate.count = 4;
        }
    }
}

PpmdModel::Symbol *PpmdModel::FindSymbol(Context *context, unsigned char value) const
{
    if (context->symbols == 1)
    {
        return OnlySymbol(context);
    }
    Symbol *symbol = SymbolsOf(context);
    while (symbol->value != value)
    {
        symbol++;
    }
    return symbol;
}

unsigned char PpmdModel::SuccessorFrequency(Context *context, unsigned char value) const
{
    const Symbol *symbol = FindSymbol(context, value);
    if (context->symbols == 1)
    {
        return symbol->frequency;
    }
    const uint32_t others = symbol->frequency - 1;
    const uint32_t rest = context->frequency_sum - context->symbols - others;
    if (2 * others <= rest)
    {
        return (unsigned char)(1 + (5 * others > rest ? 1 : 0));
    }
    return (unsigned char)(1 + (2 * others + 3 * rest - 1) / (2 * rest));
}

// Contexts for the found symbol after this one and the shorter ones, which only
// had it as text. NULL if there is no memory left.
PpmdModel::Context *PpmdModel::CreateSuccessors(bool skip_found)
{
    Symbol *without_context[ORDER_MAX];
    int count = 0;
    Context *context = m_context;
    const Ref text = Successor(*m_found);
    if (!skip_found)
    {
        without_context[count++] = m_found;
    }
    while (context->shorter != 0 && count < ORDER_MAX)
    {
        context = At<Context>(context->shorter);
        Symbol *symbol = FindSymbol(context, m_found->value);
        if (Successor(*symbol) != text)
        {
            context = At<Context>(Successor(*symbol));
            if (count == 0)
            {
                return context;
            }
            break;
        }
        without_context[count++] = symbol;
    }

    Symbol next;
    next.value = *At<unsigned char>(text);
    next.frequency = SuccessorFrequency(context, next.value);
    SetSuccessor(next, text + 1);
    while (count > 0)
    {
        const Ref created = AllocateContext();
        if (created == 0)
        {
            return NULL;
        }
        Context *longer = At<Context>(created);
        longer->symbols = 1;
        *OnlySymbol(longer) = next;
        longer->shorter = PlaceOf(context);
        SetSuccessor(*without_context[--count], created);
        context = longer;
    }
    return context;
}

static const unsigned int SHORTER_FREQUENCY_MAX = 32;

void PpmdModel::UpdateShorterContext()
{
    Context *context = At<Context>(m_context->shorter);
    Symbol *symbol = FindSymbol(context, m_found->value);
    if (context->symbols == 1)
    {
        symbol->frequency = (unsigned char)(symbol->frequency + (symbol->frequency < SHORTER_FREQUENCY_MAX ? 1 : 0));
        return;
    }
    if (symbol != SymbolsOf(context) && symbol[0].frequency >= symbol[-1].frequency)
    {
        const Symbol moved = symbol[0];
        symbol[0] = symbol[-1];
        symbol[-1] = moved;
        symbol--;
    }
    if (symbol->frequency < FREQUENCY_MAX - 9)
    {
        symbol->frequency += 2;
        context->frequency_sum += 2;
    }
}

void PpmdModel::UpdateModel()
{
    Ref found_successor = Successor(*m_found);
    if (m_found->frequency < FREQUENCY_MAX / 4 && m_context->shorter != 0)
    {
        UpdateShorterContext();
    }
    if (m_order_fall == 0)
    {
        m_context = CreateSuccessors(true);
        m_longest_context = m_context;
        if (m_context == NULL)
        {
            Restart();
            return;
        }
        SetSuccessor(*m_found, PlaceOf(m_context));
        return;
    }

    *At<unsigned char>(m_text++) = m_found->value;
    Ref successor = m_text;
    if (m_text >= m_units_start)
    {
        m_needs_more_memory = m_needs_more_memory || m_is_smaller;
        Restart();
        return;
    }
    if (found_successor == 0)
    {
        SetSuccessor(*m_found, successor);
        found_successor = PlaceOf(m_context);
    }
    else
    {
        if (found_successor <= m_text)
        {
            const Context *created = CreateSuccessors(false);
            if (created == NULL)
            {
                Restart();
                return;
            }
            found_successor = PlaceOf(created);
        }
        if (--m_order_fall == 0)
        {
            successor = found_successor;
            m_text -= (m_longest_context != m_context) ? 1 : 0;
        }
    }
    if (!AddSymbolToLongerContexts(successor))
    {
        Restart();
        return;
    }
    m_context = At<Context>(found_successor);
    m_longest_context = m_context;
}

// Those that didn't have the found symbol
bool PpmdModel::AddSymbolToLongerContexts(Ref successor)
{
    const unsigned int symbols = m_context->symbols;
    const uint32_t rest = m_context->frequency_sum - symbols - (m_found->frequency - 1);
    for (Context *context = m_longest_context; context != m_context; context = At<Context>(context->shorter))
    {
        const unsigned int count = context->symbols;
        if (!MakeRoomForSymbol(context))
        {
            return false;
        }
        if (count == 1)
        {
            context->frequency_sum = (uint16_t)(context->frequency_sum + (symbols > 3 ? 1 : 0));
        }
        else
        {
            const bool is_small = 4 * count <= symbols && context->frequency_sum <= 8 * count;
            context->frequency_sum = (uint16_t)(context->frequency_sum + (2 * count < symbols ? 1 : 0) + (is_small ? 2 : 0));
        }

        uint32_t frequency = 2 * (uint32_t)m_found->frequency * (context->frequency_sum + 6);
        const uint32_t sum = rest + context->frequency_sum;
        if (frequency < 6 * sum)
        {
            frequency = 1 + (frequency > sum ? 1 : 0) + (frequency >= 4 * sum ? 1 : 0);
            context->frequency_sum += 3;
        }
        else
        {
            frequency = 4 + (frequency >= 9 * sum ? 1 : 0) + (frequency >= 12 * sum ? 1 : 0) + (frequency >= 15 * sum ? 1 : 0);
            context->frequency_sum = (uint16_t)(context->frequency_sum + frequency);
        }
        Symbol &added = SymbolsOf(context)[count];
        added.value = m_found->value;
        added.frequency = (unsigned char)frequency;
        SetSuccessor(added, successor);
        context->symbols = (uint16_t)(count + 1);
    }
    return true;
}

// Two symbols fit in a unit
bool PpmdModel::MakeRoomForSymbol(Context *context)
{
    if (context->symbols == 1)
    {
        const Ref list = AllocateUnits(0);
        if (list == 0)
        {
            return false;
        }
        Symbol *symbol = At<Symbol>(list);
        *symbol = *OnlySymbol(context);
        const bool is_rare = symbol->frequency < FREQUENCY_MAX / 4 - 1;
        symbol->frequency = (unsigned char)(is_rare ? symbol->frequency * 2 : FREQUENCY_MAX - 4);
        context->symbol_list = list;
        context->frequency_sum = (uint16_t)(symbol->frequency + m_first_escape);
        return true;
    }
    const unsigned int units = context->symbols / 2;
    if (context->symbols % 2 != 0 || SizeIndex(units) == SizeIndex(units + 1))
    {
        return true;
    }
    const Ref list = AllocateUnits(SizeIndex(units) + 1);
    if (list == 0)
    {
        return false;
    }
    memcpy(At<char>(list), At<char>(context->symbol_list), units * UNIT);
    InsertFree(context->symbol_list, SizeIndex(units));
    context->symbol_list = list;
    return true;
}

// Halves the frequencies, so newer symbols count more
void PpmdModel::Rescale()
{
    Symbol *symbols = SymbolsOf(m_context);
    const Symbol found = *m_found;
    memmove(symbols + 1, symbols, (m_found - symbols) * sizeof(Symbol));
    symbols[0] = found;

    const unsigned int round = (m_order_fall != 0) ? 1 : 0;
    unsigned int escape_frequency = m_context->frequency_sum - symbols[0].frequency;
    symbols[0].frequency = (unsigned char)((symbols[0].frequency + 4 + round) / 2);
    unsigned int sum = symbols[0].frequency;
    for (int i = 1; i < m_context->symbols; i++)
    {
        escape_frequency -= symbols[i].frequency;
        symbols[i].frequency = (unsigned char)((symbols[i].frequency + round) / 2);
        sum += symbols[i].frequency;
        const Symbol moved = symbols[i];
        int place = i;
        while (place > 0 && moved.frequency > symbols[place - 1].frequency)
        {
            symbols[place] = symbols[place - 1];
            place--;
        }
        symbols[place] = moved;
    }
    DropUnusedSymbols(escape_frequency, sum);
}

void PpmdModel::DropUnusedSymbols(unsigned int escape_frequency, unsigned int sum)
{
    Symbol *symbols = SymbolsOf(m_context);
    const unsigned int old_count = m_context->symbols;
    unsigned int count = old_count;
    while (symbols[count - 1].frequency == 0)
    {
        count--;
    }
    escape_frequency += old_count - count;
    m_context->symbols = (uint16_t)count;
    const unsigned int old_units = (old_count + 1) / 2;
    if (count == 1)
    {
        Symbol only = symbols[0];
        do
        {
            only.frequency = (unsigned char)(only.frequency - only.frequency / 2);
            escape_frequency /= 2;
        } while (escape_frequency > 1);
        InsertFree(m_context->symbol_list, SizeIndex(old_units));
        m_found = OnlySymbol(m_context);
        *m_found = only;
        return;
    }
    const unsigned int units = (count + 1) / 2;
    if (units != old_units)
    {
        m_context->symbol_list = ShrinkBlock(m_context->symbol_list, old_units, units);
    }
    m_context->frequency_sum = (uint16_t)(sum + escape_frequency - escape_frequency / 2);
    m_found = SymbolsOf(m_context);
}

PpmdModel::EscapeEstimate *PpmdModel::EstimateEscape(unsigned int masked, uint32_t &frequency)
{
    const unsigned int symbols = m_context->symbols;
    if (symbols == 256)
    {
        frequency = 1;
        return &m_no_estimate;
    }
    const unsigned int left = symbols - masked;
    const unsigned int in_shorter = At<Context>(m_context->shorter)->symbols;
    unsigned int kind = m_high_bits_flag;
    kind += (left < in_shorter - symbols) ? 1 : 0;
    kind += (m_context->frequency_sum < 11 * symbols) ? 2 : 0;
    kind += (masked > left) ? 4 : 0;
    EscapeEstimate *estimate = &m_escapes[m_count_to_escape[left - 1]][kind];
    const unsigned int mean = estimate->sum >> estimate->shift;
    estimate->sum = (uint16_t)(estimate->sum - mean);
    frequency = (mean == 0) ? 1 : mean;
    return estimate;
}

uint16_t &PpmdModel::OnlySymbolProbability()
{
    const Symbol *symbol = OnlySymbol(m_context);
    m_high_bits_flag = high_bits_flag(m_found->value);
    unsigned int kind = m_previous_success + m_high_bits_flag + 2 * high_bits_flag(symbol->value);
    kind += m_count_to_only[At<Context>(m_context->shorter)->symbols - 1];
    kind += (m_run_length < 0) ? 32 : 0;
    return m_only_symbol[symbol->frequency - 1][kind];
}

uint32_t PpmdModel::Threshold(uint32_t total)
{
    m_range /= total;
    return (m_range == 0) ? total : m_code / m_range;
}

void PpmdModel::Narrow(PpmdSource &source, uint32_t start, uint32_t size)
{
    m_low += start * m_range;
    m_code -= start * m_range;
    m_range *= size;
    while ((m_low ^ (m_low + m_range)) < RANGE_TOP || m_range < RANGE_BOTTOM)
    {
        if ((m_low ^ (m_low + m_range)) >= RANGE_TOP)
        {
            m_range = (0 - m_low) & (RANGE_BOTTOM - 1);
        }
        m_code = m_code << 8 | source.NextByte();
        m_range <<= 8;
        m_low <<= 8;
    }
}

void PpmdModel::Mask(const Symbol *symbols, unsigned int count)
{
    for (unsigned int i = 0; i < count; i++)
    {
        m_masked[symbols[i].value] = m_mask;
    }
}

int PpmdModel::Decode(PpmdSource &source)
{
    if (m_damaged || m_needs_more_memory)
    {
        return DAMAGED;
    }
    if (++m_mask == 0)
    {
        memset(m_masked, 0, sizeof(m_masked));
        m_mask = 1;
    }
    bool found = (m_context->symbols == 1) ? DecodeOnly(source) : DecodeKnown(source);
    while (!found && !m_damaged)
    {
        found = DecodeEscaped(source);
    }
    if (m_damaged)
    {
        return DAMAGED;
    }
    const int value = m_found->value;
    NextContext();
    return value;
}

void PpmdModel::NextContext()
{
    const Ref successor = Successor(*m_found);
    if (m_order_fall == 0 && successor > m_text)
    {
        m_context = At<Context>(successor);
        m_longest_context = m_context;
        return;
    }
    UpdateModel();
}

bool PpmdModel::DecodeKnown(PpmdSource &source)
{
    Symbol *symbols = SymbolsOf(m_context);
    const uint32_t total = m_context->frequency_sum;
    const uint32_t threshold = Threshold(total);
    if (threshold >= total)
    {
        m_damaged = true;
        return false;
    }
    uint32_t end = 0;
    for (unsigned int i = 0; i < m_context->symbols; i++)
    {
        const uint32_t start = end;
        end += symbols[i].frequency;
        if (threshold < end)
        {
            Narrow(source, start, end - start);
            m_found = symbols + i;
            if (i == 0)
            {
                FoundFirst();
            }
            else
            {
                FoundOther(symbols + i);
            }
            return true;
        }
    }
    m_previous_success = 0;
    m_high_bits_flag = high_bits_flag(m_found->value);
    Narrow(source, end, total - end);
    Mask(symbols, m_context->symbols);
    return false;
}

void PpmdModel::FoundFirst()
{
    m_previous_success = (2u * m_found->frequency > m_context->frequency_sum) ? 1 : 0;
    m_run_length += m_previous_success;
    m_context->frequency_sum += 4;
    m_found->frequency += 4;
    if (m_found->frequency > FREQUENCY_MAX)
    {
        Rescale();
    }
}

void PpmdModel::FoundOther(Symbol *symbol)
{
    m_previous_success = 0;
    symbol->frequency += 4;
    m_context->frequency_sum += 4;
    if (symbol[0].frequency <= symbol[-1].frequency)
    {
        return;
    }
    const Symbol moved = symbol[0];
    symbol[0] = symbol[-1];
    symbol[-1] = moved;
    m_found = symbol - 1;
    if (m_found->frequency > FREQUENCY_MAX)
    {
        Rescale();
    }
}

bool PpmdModel::DecodeOnly(PpmdSource &source)
{
    static const unsigned char escapes[16] = {25, 14, 9, 7, 5, 5, 4, 4, 4, 3, 3, 3, 2, 2, 2, 2};
    uint16_t &probability = OnlySymbolProbability();
    Symbol *symbol = OnlySymbol(m_context);
    const uint32_t threshold = Threshold(PROBABILITY_ONE);
    const uint32_t old_probability = probability;
    probability = (uint16_t)(probability - probability_step(probability));
    if (threshold < old_probability)
    {
        Narrow(source, 0, old_probability);
        probability += INTERVAL;
        m_found = symbol;
        symbol->frequency = (unsigned char)(symbol->frequency + (symbol->frequency < 128 ? 1 : 0));
        m_previous_success = 1;
        m_run_length++;
        return true;
    }
    Narrow(source, old_probability, PROBABILITY_ONE - old_probability);
    m_first_escape = escapes[probability >> 10];
    m_previous_success = 0;
    Mask(symbol, 1);
    return false;
}

// In a shorter context, without the symbols that would have been found already
bool PpmdModel::DecodeEscaped(PpmdSource &source)
{
    const unsigned int masked = m_context->symbols;
    do
    {
        m_order_fall++;
        if (m_context->shorter == 0)
        {
            m_damaged = true;
            return false;
        }
        m_context = At<Context>(m_context->shorter);
    } while (m_context->symbols == masked);

    Symbol *symbols = SymbolsOf(m_context);
    uint32_t known = 0;
    for (unsigned int i = 0; i < m_context->symbols; i++)
    {
        known += (m_masked[symbols[i].value] == m_mask) ? 0 : symbols[i].frequency;
    }
    uint32_t escape_frequency;
    EscapeEstimate *estimate = EstimateEscape(masked, escape_frequency);
    const uint32_t total = known + escape_frequency;
    const uint32_t threshold = Threshold(total);
    if (threshold >= total)
    {
        m_damaged = true;
        return false;
    }
    if (threshold >= known)
    {
        Narrow(source, known, escape_frequency);
        estimate->sum = (uint16_t)(estimate->sum + total);
        Mask(symbols, m_context->symbols);
        return false;
    }

    uint32_t end = 0;
    Symbol *symbol = symbols - 1;
    while (end <= threshold)
    {
        symbol++;
        end += (m_masked[symbol->value] == m_mask) ? 0 : symbol->frequency;
    }
    Narrow(source, end - symbol->frequency, symbol->frequency);
    if (estimate->shift < PERIOD_BITS && --estimate->count == 0)
    {
        estimate->sum = (uint16_t)(estimate->sum * 2);
        estimate->count = (unsigned char)(3 << estimate->shift++);
    }
    m_found = symbol;
    m_context->frequency_sum += 4;
    symbol->frequency += 4;
    if (symbol->frequency > FREQUENCY_MAX)
    {
        Rescale();
    }
    m_run_length = m_first_run_length;
    return true;
}
