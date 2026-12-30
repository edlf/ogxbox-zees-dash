#include "flac_encoder.h"

static const size_t FRAME_SAMPLES = 4096;
static const uint32_t SAMPLE_RATE = 44100;
static const int SAMPLE_BITS = 16;

// In frame headers
static const uint32_t FRAME_SYNC = 0xFFF8;
static const uint32_t SIZE_IS_4096 = 12;
static const uint32_t SIZE_FOLLOWS = 7;
static const uint32_t RATE_IS_44100 = 9;
static const uint32_t SAMPLES_HAVE_16_BITS = 4;

// Blocks of the file's header
static const uint32_t BLOCK_STREAM_INFO = 0;
static const uint32_t BLOCK_TAGS = 4;
static const uint32_t LAST_BLOCK = 0x80;
static const uint32_t STREAM_INFO_SIZE = 34;

static const uint32_t CRC8_POLYNOMIAL = 0x07;
static const uint32_t CRC16_POLYNOMIAL = 0x8005;

static uint32_t checksum(const std::string &bytes, int width, uint32_t polynomial)
{
    const uint32_t top = (uint32_t)1 << (width - 1);
    uint32_t crc = 0;
    for (size_t i = 0; i < bytes.size(); i++)
    {
        crc ^= (uint32_t)(unsigned char)bytes[i] << (width - 8);
        for (int bit = 0; bit < 8; bit++)
        {
            crc = (crc & top) ? (crc << 1) ^ polynomial : crc << 1;
        }
    }
    return crc & (2 * top - 1);
}

FlacEncoder::FlacEncoder(ByteSink &frames, const std::vector<std::string> &tags)
    : m_frames(frames), m_tags(tags), m_sample_count(0), m_frame_count(0), m_smallest_frame(0), m_largest_frame(0)
{
}

bool FlacEncoder::Write(const int16_t *samples, size_t count)
{
    m_md5.Add(samples, count * FLAC_CHANNELS * sizeof(samples[0]));
    m_sample_count += count;
    for (size_t i = 0; i < count; i++)
    {
        const int32_t left = samples[2 * i];
        const int32_t right = samples[2 * i + 1];
        m_samples[CHANNEL_LEFT].push_back(left);
        m_samples[CHANNEL_RIGHT].push_back(right);
        m_samples[CHANNEL_MIDDLE].push_back((left + right) >> 1);
        m_samples[CHANNEL_SIDE].push_back(left - right);
        if (m_samples[CHANNEL_LEFT].size() == FRAME_SAMPLES && !WriteFrame())
        {
            return false;
        }
    }
    return true;
}

bool FlacEncoder::Finish()
{
    return m_samples[CHANNEL_LEFT].empty() || WriteFrame();
}

const FlacEncoder::ChannelPair &FlacEncoder::BestPair() const
{
    static const ChannelPair pairs[] = {
        {CHANNEL_LEFT, CHANNEL_RIGHT, 1}, {CHANNEL_LEFT, CHANNEL_SIDE, 8}, {CHANNEL_SIDE, CHANNEL_RIGHT, 9}, {CHANNEL_MIDDLE, CHANNEL_SIDE, 10}};
    size_t best = 0;
    uint64_t best_bits = UINT64_MAX;
    for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); i++)
    {
        const uint64_t bits = m_subframes[pairs[i].first].Bits() + m_subframes[pairs[i].second].Bits();
        best = (bits < best_bits) ? i : best;
        best_bits = (bits < best_bits) ? bits : best_bits;
    }
    return pairs[best];
}

// Like UTF-8, but longer
static void put_frame_number(BitWriter &bits, uint32_t number)
{
    if (number < 0x80)
    {
        bits.Put(number, 8);
        return;
    }
    int more = 1; // Bytes after the first, with 6 bits each
    while (number >> (6 * more + 6 - more) != 0)
    {
        more++;
    }
    bits.Put(0xFF00 >> (more + 1) | number >> (6 * more), 8);
    for (int i = more - 1; i >= 0; i--)
    {
        bits.Put(0x80 | (number >> (6 * i) & 0x3F), 8);
    }
}

void FlacEncoder::PutFrameHeader(const ChannelPair &pair)
{
    const size_t count = m_samples[CHANNEL_LEFT].size();
    m_bits.Put(FRAME_SYNC, 16);
    m_bits.Put(count == FRAME_SAMPLES ? SIZE_IS_4096 : SIZE_FOLLOWS, 4);
    m_bits.Put(RATE_IS_44100, 4);
    m_bits.Put(pair.code, 4);
    m_bits.Put(SAMPLES_HAVE_16_BITS << 1, 4);
    put_frame_number(m_bits, m_frame_count);
    if (count != FRAME_SAMPLES)
    {
        m_bits.Put((uint32_t)count - 1, 16);
    }
    m_bits.Put(checksum(m_bits.Bytes(), 8, CRC8_POLYNOMIAL), 8);
}

bool FlacEncoder::WriteFrame()
{
    for (int i = 0; i < CHANNEL_COUNT; i++)
    {
        // The difference can be twice as large
        m_subframes[i].Plan(m_samples[i], i == CHANNEL_SIDE ? SAMPLE_BITS + 1 : SAMPLE_BITS);
    }
    const ChannelPair &pair = BestPair();
    m_bits.Clear();
    PutFrameHeader(pair);
    m_subframes[pair.first].Write(m_bits);
    m_subframes[pair.second].Write(m_bits);
    m_bits.Align();
    m_bits.Put(checksum(m_bits.Bytes(), 16, CRC16_POLYNOMIAL), 16);

    const size_t size = m_bits.Bytes().size();
    m_smallest_frame = (m_frame_count == 0 || size < m_smallest_frame) ? size : m_smallest_frame;
    m_largest_frame = (size > m_largest_frame) ? size : m_largest_frame;
    m_frame_count++;
    for (int i = 0; i < CHANNEL_COUNT; i++)
    {
        m_samples[i].clear();
    }
    return m_frames.Write(m_bits.Bytes().c_str(), size);
}

static void put_tag_size(std::string &block, size_t size)
{
    for (int shift = 0; shift < 32; shift += 8)
    {
        block += (char)(size >> shift);
    }
}

static std::string make_tag_block(const std::vector<std::string> &tags)
{
    static const char ENCODER[] = "Zee's Dash";
    std::string block;
    put_tag_size(block, sizeof(ENCODER) - 1);
    block += ENCODER;
    put_tag_size(block, tags.size());
    for (size_t i = 0; i < tags.size(); i++)
    {
        put_tag_size(block, tags[i].size());
        block += tags[i];
    }
    return block;
}

std::string FlacEncoder::Header() const
{
    const std::string tags = make_tag_block(m_tags);
    BitWriter info;
    info.Put(BLOCK_STREAM_INFO, 8);
    info.Put(STREAM_INFO_SIZE, 24);
    info.Put(FRAME_SAMPLES, 16); // The least and the most, without the last frame
    info.Put(FRAME_SAMPLES, 16);
    info.Put((uint32_t)m_smallest_frame, 24);
    info.Put((uint32_t)m_largest_frame, 24);
    info.Put(SAMPLE_RATE, 20);
    info.Put(FLAC_CHANNELS - 1, 3);
    info.Put(SAMPLE_BITS - 1, 5);
    info.Put((uint32_t)(m_sample_count >> 32), 4);
    info.Put((uint32_t)m_sample_count, 32);
    BitWriter tag_header;
    tag_header.Put(LAST_BLOCK | BLOCK_TAGS, 8);
    tag_header.Put((uint32_t)tags.size(), 24);
    return "fLaC" + info.Bytes() + m_md5.Digest() + tag_header.Bytes() + tags;
}
