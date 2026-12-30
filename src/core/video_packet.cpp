#include "video_packet.h"
#include <string.h>

static const uint32_t PICTURES_SIZE_MASK = 0x7FFFFF;
static const uint32_t FRAME_COUNT_SHIFT = 23;
static const uint32_t FRAME_COUNT_MASK = 0xFF;
static const uint32_t HAS_SETTINGS = 0x80000000;
static const uint32_t FRAME_SIZE_MASK = 0x1FFFF; // In numbers, less one
static const uint32_t FRAME_TIME_SHIFT = 17;     // Since the picture before
static const uint32_t DEPENDS_ON_OTHERS = 0x80000000;
static const uint32_t SOUND_SIZE_MASK = 0x7FFFFF;
static const size_t NUMBER_SIZE = sizeof(uint32_t);
static const size_t PACKET_ALIGNMENT = 4096;

static const uint16_t FORMAT_PCM = 1;
static const uint16_t FORMAT_ADPCM = 0x69;
static const unsigned int ADPCM_BLOCK_SAMPLES = 64;
static const unsigned int ADPCM_BLOCK_SIZE = 36;

size_t VideoHeaderSize(const VideoFileHeader &header)
{
    return sizeof(header) + header.track_count * sizeof(VideoTrack);
}

unsigned int FrameCount(const VideoPacketHeader &packet)
{
    return (packet.pictures >> FRAME_COUNT_SHIFT) & FRAME_COUNT_MASK;
}

// 0 past the end
static uint32_t read_number(const std::string &data, size_t offset)
{
    uint32_t number = 0;
    if (offset + NUMBER_SIZE <= data.size())
    {
        memcpy(&number, data.c_str() + offset, NUMBER_SIZE);
    }
    return number;
}

static std::string number_bytes(uint32_t number)
{
    return std::string((const char *)&number, NUMBER_SIZE);
}

// Whole blocks, 0 for sound it doesn't know
static size_t sound_size(const VideoTrack &track, unsigned int milliseconds)
{
    const unsigned long long samples = (unsigned long long)milliseconds * track.samples_per_second / 1000;
    if (track.format == FORMAT_ADPCM)
    {
        return (size_t)(samples / ADPCM_BLOCK_SAMPLES) * ADPCM_BLOCK_SIZE * track.channels;
    }
    return (track.format == FORMAT_PCM) ? (size_t)samples * track.channels * track.bits / 8 : 0;
}

VideoPacketData::VideoPacketData(const std::string &first) : m_data(first), m_start(0)
{
    VideoFileHeader header;
    memset(&header, 0, sizeof(header));
    memcpy(&header, first.c_str(), (first.size() < sizeof(header)) ? first.size() : sizeof(header));
    m_start = VideoHeaderSize(header);
    if (m_start <= first.size())
    {
        m_file_header = first.substr(0, m_start);
        m_tracks.resize(header.track_count);
        for (size_t i = 0; i < m_tracks.size(); i++)
        {
            memcpy(&m_tracks[i], first.c_str() + sizeof(header) + i * sizeof(VideoTrack), sizeof(VideoTrack));
        }
    }
    ReadFrames();
}

VideoPacketData::VideoPacketData(const std::string &data, const VideoPacketData &first) : m_data(data), m_tracks(first.m_tracks), m_start(0)
{
    ReadFrames();
}

size_t VideoPacketData::PicturesStart() const
{
    return m_start + sizeof(m_header) + m_tracks.size() * NUMBER_SIZE;
}

size_t VideoPacketData::SoundStart() const
{
    return m_start + sizeof(m_header) + (m_header.pictures & PICTURES_SIZE_MASK);
}

void VideoPacketData::ReadFrames()
{
    memset(&m_header, 0, sizeof(m_header));
    if (m_start + sizeof(m_header) > m_data.size())
    {
        return;
    }
    memcpy(&m_header, m_data.c_str() + m_start, sizeof(m_header));
    size_t offset = PicturesStart();
    if (offset + NUMBER_SIZE > m_data.size())
    {
        return;
    }
    if (m_header.pictures & HAS_SETTINGS)
    {
        m_settings = m_data.substr(offset, NUMBER_SIZE);
        offset += NUMBER_SIZE;
    }
    unsigned int time = 0;
    for (unsigned int i = 0; i < FrameCount(m_header); i++)
    {
        const uint32_t header = read_number(m_data, offset);
        const size_t size = ((header & FRAME_SIZE_MASK) + 1) * NUMBER_SIZE;
        if (offset + NUMBER_SIZE + size > m_data.size())
        {
            m_frames.clear();
            return;
        }
        // The first one's is since the packet before
        time += (i == 0) ? 0 : header >> FRAME_TIME_SHIFT;
        const VideoFrame frame = {offset, time, (read_number(m_data, offset + NUMBER_SIZE) & DEPENDS_ON_OTHERS) == 0};
        m_frames.push_back(frame);
        offset += NUMBER_SIZE + size;
    }
    if (offset > SoundStart() || SoundStart() + SoundSize() > m_data.size())
    {
        m_frames.clear();
    }
}

// All tracks'
size_t VideoPacketData::SoundSize() const
{
    size_t size = 0;
    for (size_t i = 0; i < m_tracks.size(); i++)
    {
        size += SoundEntry(i) & SOUND_SIZE_MASK;
    }
    return size;
}

uint32_t VideoPacketData::SoundEntry(size_t track) const
{
    return read_number(m_data, m_start + sizeof(m_header) + track * NUMBER_SIZE);
}

// Only with sound is it the real time, otherwise it's the same for each picture
uint32_t VideoPacketData::MillisecondsFrom(size_t frame) const
{
    if (m_tracks.empty())
    {
        return (uint32_t)(m_header.milliseconds * (m_frames.size() - frame) / m_frames.size());
    }
    const unsigned int time = m_frames[frame].time;
    return (m_header.milliseconds > time) ? m_header.milliseconds - time : 0;
}

std::string VideoPacketData::StartAt(size_t frame, const VideoPacketData &first) const
{
    const VideoFrame &start = m_frames[frame];
    const size_t sound_start = SoundStart();
    std::string pictures = first.m_settings + m_data.substr(start.offset, sound_start - start.offset);
    const size_t frame_header = first.m_settings.size();
    pictures.replace(frame_header, NUMBER_SIZE, number_bytes(read_number(pictures, frame_header) & FRAME_SIZE_MASK));

    std::string sizes;
    std::string sound;
    size_t offset = sound_start;
    for (size_t i = 0; i < m_tracks.size(); i++)
    {
        const uint32_t entry = SoundEntry(i);
        const size_t size = entry & SOUND_SIZE_MASK;
        const size_t left_out = (sound_size(m_tracks[i], start.time) < size) ? sound_size(m_tracks[i], start.time) : size;
        sizes += number_bytes(entry - (uint32_t)left_out);
        sound += m_data.substr(offset + left_out, size - left_out);
        offset += size;
    }

    const uint32_t count = (uint32_t)(m_frames.size() - frame) << FRAME_COUNT_SHIFT;
    const uint32_t settings = first.m_settings.empty() ? 0 : HAS_SETTINGS;
    std::string packet = first.m_file_header + number_bytes(m_header.next_packet_size) +
                         number_bytes((uint32_t)(sizes.size() + pictures.size()) | count | settings) + number_bytes(MillisecondsFrom(frame)) + sizes +
                         pictures + sound;
    packet.resize((packet.size() + PACKET_ALIGNMENT - 1) / PACKET_ALIGNMENT * PACKET_ALIGNMENT, '\0');

    VideoFileHeader header;
    memcpy(&header, packet.c_str(), sizeof(header));
    header.next_packet_size = m_header.next_packet_size;
    header.packet_size = (uint32_t)packet.size();
    header.largest_packet_size = (header.packet_size > header.largest_packet_size) ? header.packet_size : header.largest_packet_size;
    memcpy(&packet[0], &header, sizeof(header));
    return packet;
}
