#ifndef FLAC_SUBFRAME_H_
#define FLAC_SUBFRAME_H_

// One channel of a FLAC frame. Each sample is guessed from those before it, and
// only how far off that was is written. No XDK headers.

#include "bit_writer.h"
#include <stddef.h>
#include <stdint.h>
#include <vector>

class FlacSubframe
{
  public:
    // Finds the smallest way to write them. samples must stay until Write().
    void Plan(const std::vector<int32_t> &samples, int sample_bits);
    // About, never less than it takes
    uint64_t Bits() const
    {
        return m_bits;
    }
    void Write(BitWriter &bits) const;

  private:
    enum Kind
    {
        SUBFRAME_CONSTANT, // All the same
        SUBFRAME_VERBATIM, // As they are, for noise
        SUBFRAME_FIXED
    };
    static const int ORDER_COUNT = 5;         // Up to 4 samples before
    static const int MAX_PARTITION_ORDER = 6; // 64 parts, each with its own parameter

    int BestOrder() const;
    void MakeErrors();
    void PlanPartitions();
    // What it takes with 2 ^ partition_order parts, whose sums of errors are sums
    uint64_t ChooseParameters(int partition_order, const std::vector<uint64_t> &sums, std::vector<int> &parameters) const;
    size_t PartitionSize(int partition_order, size_t partition) const;
    void WriteErrors(BitWriter &bits) const;

    const int32_t *m_samples;
    size_t m_count;
    int m_sample_bits;
    Kind m_kind;
    int m_order;                    // Samples before that the guess uses
    std::vector<uint32_t> m_errors; // Even for those above the guess, odd below
    int m_partition_order;
    std::vector<int> m_parameters; // How many low bits of the errors are written as they are
    uint64_t m_bits;
};

#endif // FLAC_SUBFRAME_H_
