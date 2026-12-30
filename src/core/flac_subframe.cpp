#include "flac_subframe.h"
#include <algorithm>

static const uint32_t TYPE_CONSTANT = 0x00;
static const uint32_t TYPE_VERBATIM = 0x01;
static const uint32_t TYPE_FIXED = 0x08; // And the order
static const int HEADER_BITS = 8;

static const int CODING_BITS = 2 + 4; // The method, 0, and the partition order
static const int PARAMETER_BITS = 4;
static const int MAX_PARAMETER = 14;

static uint32_t magnitude(int32_t value)
{
    return (uint32_t)(value < 0 ? -value : value);
}

void FlacSubframe::Plan(const std::vector<int32_t> &samples, int sample_bits)
{
    const uint64_t verbatim_bits = HEADER_BITS + (uint64_t)samples.size() * sample_bits;
    m_samples = &samples[0];
    m_count = samples.size();
    m_sample_bits = sample_bits;
    if (std::count(samples.begin(), samples.end(), samples[0]) == (int)m_count)
    {
        m_kind = SUBFRAME_CONSTANT;
        m_bits = HEADER_BITS + sample_bits;
        return;
    }
    m_kind = SUBFRAME_FIXED;
    m_order = BestOrder();
    MakeErrors();
    PlanPartitions();
    if (m_bits >= verbatim_bits)
    {
        m_kind = SUBFRAME_VERBATIM;
        m_bits = verbatim_bits;
    }
}

// Each order's error is how much the one before it changed
int FlacSubframe::BestOrder() const
{
    uint64_t sums[ORDER_COUNT] = {0};
    int32_t last[ORDER_COUNT] = {0};
    for (size_t i = 0; i < m_count; i++)
    {
        int32_t error = m_samples[i];
        for (int order = 0; order < ORDER_COUNT; order++)
        {
            const int32_t change = error - last[order];
            last[order] = error;
            // The first ones are written as they are
            sums[order] += (i >= ORDER_COUNT - 1) ? magnitude(error) : 0;
            error = change;
        }
    }
    const int best = (int)(std::min_element(sums, sums + ORDER_COUNT) - sums);
    return (m_count <= ORDER_COUNT) ? 0 : best;
}

static int32_t guess(int order, const int32_t *next)
{
    switch (order)
    {
    case 0:
        return 0;
    case 1:
        return next[-1];
    case 2:
        return 2 * next[-1] - next[-2];
    case 3:
        return 3 * (next[-1] - next[-2]) + next[-3];
    default:
        return 4 * (next[-1] + next[-3]) - 6 * next[-2] - next[-4];
    }
}

void FlacSubframe::MakeErrors()
{
    m_errors.resize(m_count - m_order);
    for (size_t i = m_order; i < m_count; i++)
    {
        const int32_t error = m_samples[i] - guess(m_order, m_samples + i);
        m_errors[i - m_order] = ((uint32_t)error << 1) ^ (uint32_t)(error >> 31);
    }
}

// The first is shorter by the samples that are written as they are
size_t FlacSubframe::PartitionSize(int partition_order, size_t partition) const
{
    return (m_count >> partition_order) - (partition == 0 ? m_order : 0);
}

void FlacSubframe::PlanPartitions()
{
    int order = 0;
    while (order < MAX_PARTITION_ORDER && (m_count >> order) % 2 == 0 && (m_count >> (order + 1)) > (size_t)m_order)
    {
        order++;
    }
    std::vector<uint64_t> sums((size_t)1 << order, 0);
    size_t next = 0;
    for (size_t i = 0; i < sums.size(); i++)
    {
        for (size_t end = next + PartitionSize(order, i); next < end; next++)
        {
            sums[i] += m_errors[next];
        }
    }
    m_bits = UINT64_MAX;
    for (; order >= 0; order--)
    {
        std::vector<int> parameters;
        const uint64_t bits = ChooseParameters(order, sums, parameters);
        if (bits < m_bits)
        {
            m_bits = bits;
            m_partition_order = order;
            m_parameters.swap(parameters);
        }
        // Pairs become one for the next
        for (size_t i = 0; i < sums.size() / 2; i++)
        {
            sums[i] = sums[2 * i] + sums[2 * i + 1];
        }
        sums.resize(sums.size() / 2);
    }
    m_bits += HEADER_BITS + m_order * m_sample_bits + CODING_BITS;
}

uint64_t FlacSubframe::ChooseParameters(int partition_order, const std::vector<uint64_t> &sums, std::vector<int> &parameters) const
{
    uint64_t total = 0;
    for (size_t i = 0; i < sums.size(); i++)
    {
        const uint64_t size = PartitionSize(partition_order, i);
        uint64_t best_bits = UINT64_MAX;
        int best = 0;
        for (int parameter = 0; parameter <= MAX_PARAMETER; parameter++)
        {
            const uint64_t bits = size * (parameter + 1) + (sums[i] >> parameter);
            best = (bits < best_bits) ? parameter : best;
            best_bits = (bits < best_bits) ? bits : best_bits;
        }
        parameters.push_back(best);
        total += PARAMETER_BITS + best_bits;
    }
    return total;
}

void FlacSubframe::WriteErrors(BitWriter &bits) const
{
    bits.Put(0, CODING_BITS - PARAMETER_BITS);
    bits.Put(m_partition_order, PARAMETER_BITS);
    size_t next = 0;
    for (size_t i = 0; i < m_parameters.size(); i++)
    {
        const int parameter = m_parameters[i];
        bits.Put(parameter, PARAMETER_BITS);
        for (size_t end = next + PartitionSize(m_partition_order, i); next < end; next++)
        {
            bits.PutZeros(m_errors[next] >> parameter);
            bits.Put(((uint32_t)1 << parameter) | (m_errors[next] & (((uint32_t)1 << parameter) - 1)), parameter + 1);
        }
    }
}

void FlacSubframe::Write(BitWriter &bits) const
{
    const uint32_t type = (m_kind == SUBFRAME_CONSTANT) ? TYPE_CONSTANT : (m_kind == SUBFRAME_VERBATIM) ? TYPE_VERBATIM : TYPE_FIXED | m_order;
    const size_t as_they_are = (m_kind == SUBFRAME_CONSTANT) ? 1 : (m_kind == SUBFRAME_VERBATIM) ? m_count : m_order;
    // A zero, the type, and that no low bits are left out
    bits.Put(type << 1, HEADER_BITS);
    for (size_t i = 0; i < as_they_are; i++)
    {
        bits.Put((uint32_t)m_samples[i], m_sample_bits);
    }
    if (m_kind == SUBFRAME_FIXED)
    {
        WriteErrors(bits);
    }
}
