#ifndef PPMD_MODEL_H_
#define PPMD_MODEL_H_

#include "heap_block.h"
#include <stdint.h>

// Where the packed bytes come from
class PpmdSource
{
  public:
    virtual ~PpmdSource()
    {
    }
    virtual unsigned char NextByte() = 0;
};

// Dmitry Shkarin's PPMd, variant H, with rar's range coder: predicts each byte
// from the ones before it. Every byte must update the model just as it did when
// packing.
class PpmdModel
{
  public:
    static const int ORDER_MAX = 64;
    static const int DAMAGED = -1;

    PpmdModel();

    // The memory the packer had. With less than that the model works until it's
    // full, see NeedsMoreMemory().
    bool Allocate(uint32_t packer_size, uint32_t size_max);
    bool IsReady() const
    {
        return m_memory.Data() != NULL && m_max_order != 0;
    }
    void Start(int max_order);
    void StartDecoder(PpmdSource &source);
    // A byte or DAMAGED
    int Decode(PpmdSource &source);
    bool NeedsMoreMemory() const
    {
        return m_needs_more_memory;
    }

  private:
    // Places in the memory, 0 for none
    typedef uint32_t Ref;

    struct Symbol
    {
        unsigned char value;
        unsigned char frequency;
        uint16_t successor_low; // A context, or the text that will become one
        uint16_t successor_high;
    };
    struct Context
    {
        uint16_t symbols;
        uint16_t frequency_sum; // With one symbol, that is from here on
        Ref symbol_list;
        Ref shorter;
    };
    // In a free block, with its size
    struct FreeBlock
    {
        uint16_t in_use;
        uint16_t units;
        Ref next;
        Ref previous;
    };
    // How likely it is that none of a context's symbols comes
    struct EscapeEstimate
    {
        uint16_t sum;
        unsigned char shift;
        unsigned char count;
    };

    static const int BLOCK_SIZES = 38;
    static const uint32_t UNIT = 12;

    template <typename T> T *At(Ref place) const
    {
        return reinterpret_cast<T *>(m_memory.Data() + place);
    }
    Ref PlaceOf(const void *data) const
    {
        return (Ref)(static_cast<const unsigned char *>(data) - m_memory.Data());
    }
    static Ref Successor(const Symbol &symbol)
    {
        return symbol.successor_low | (Ref)symbol.successor_high << 16;
    }
    static void SetSuccessor(Symbol &symbol, Ref successor)
    {
        symbol.successor_low = (uint16_t)successor;
        symbol.successor_high = (uint16_t)(successor >> 16);
    }
    static Symbol *OnlySymbol(Context *context)
    {
        return reinterpret_cast<Symbol *>(&context->frequency_sum);
    }
    Symbol *SymbolsOf(const Context *context) const
    {
        return At<Symbol>(context->symbol_list);
    }
    Symbol *FindSymbol(Context *context, unsigned char value) const;

    // Memory
    void InsertFree(Ref block, int size_index);
    Ref RemoveFree(int size_index);
    void InsertRest(Ref block, unsigned int units);
    void SplitBlock(Ref block, int old_index, int new_index);
    void JoinFreeBlocks();
    Ref AllocateUnits(int size_index);
    Ref AllocateRarely(int size_index);
    Ref AllocateContext();
    Ref ShrinkBlock(Ref block, unsigned int old_units, unsigned int new_units);
    int SizeIndex(unsigned int units) const
    {
        return m_units_to_index[units - 1];
    }

    // Model
    void Restart();
    void NextContext();
    void UpdateModel();
    void UpdateShorterContext();
    bool AddSymbolToLongerContexts(Ref successor);
    bool MakeRoomForSymbol(Context *context);
    Context *CreateSuccessors(bool skip_found);
    unsigned char SuccessorFrequency(Context *context, unsigned char value) const;
    void Rescale();
    void DropUnusedSymbols(unsigned int escape_frequency, unsigned int sum);
    EscapeEstimate *EstimateEscape(unsigned int masked, uint32_t &frequency);
    uint16_t &OnlySymbolProbability();

    // Decoding
    bool DecodeKnown(PpmdSource &source);
    bool DecodeOnly(PpmdSource &source);
    bool DecodeEscaped(PpmdSource &source);
    void FoundFirst();
    void FoundOther(Symbol *symbol);
    uint32_t Threshold(uint32_t total);
    void Narrow(PpmdSource &source, uint32_t start, uint32_t size);
    void Mask(const Symbol *symbols, unsigned int count);

    HeapBlock m_memory;
    uint32_t m_size;
    bool m_is_smaller; // Than the packer's
    bool m_needs_more_memory;
    bool m_damaged;

    Ref m_text;
    Ref m_units_start;
    Ref m_low_unit;
    Ref m_high_unit;
    Ref m_free[BLOCK_SIZES];
    int m_join_count;
    unsigned char m_index_to_units[BLOCK_SIZES];
    unsigned char m_units_to_index[128];

    int m_max_order;
    int m_order_fall;
    int m_run_length;
    int m_first_run_length;
    unsigned int m_previous_success;
    unsigned int m_high_bits_flag;
    unsigned int m_first_escape;
    Context *m_context;
    Context *m_longest_context;
    Symbol *m_found;
    uint16_t m_only_symbol[128][64];
    EscapeEstimate m_escapes[25][16];
    EscapeEstimate m_no_estimate;
    unsigned char m_count_to_escape[256];
    unsigned char m_count_to_only[256];
    unsigned char m_masked[256]; // m_mask for those that can't come
    unsigned char m_mask;

    uint32_t m_range;
    uint32_t m_code;
    uint32_t m_low;
};

#endif // PPMD_MODEL_H_
