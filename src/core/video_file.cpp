#include "video_file.h"
#include "video_packet.h"
#include <algorithm>
#include <string.h>

static const uint32_t SMALLEST_PACKET = sizeof(VideoPacketHeader);

static bool starts_after(unsigned int milliseconds, const VideoPacket &packet)
{
    return milliseconds < packet.start;
}

bool VideoIndex::Read(ByteSource &file)
{
    m_packets.clear();
    if (!ReadPackets(file))
    {
        m_packets.clear();
    }
    return !m_packets.empty();
}

bool VideoIndex::ReadPackets(ByteSource &file)
{
    VideoFileHeader header;
    if (!file.Read(0, &header, sizeof(header)) || memcmp(header.magic, VIDEO_MAGIC, sizeof(header.magic)) != 0)
    {
        return false;
    }
    m_milliseconds = header.milliseconds;
    unsigned long long offset = 0;
    unsigned long long frames = 0;
    unsigned int time = 0;
    uint32_t size = header.packet_size;
    std::vector<unsigned long long> first_frames;
    while (size != 0)
    {
        VideoPacketHeader packet;
        const unsigned long long start = offset + (offset == 0 ? VideoHeaderSize(header) : 0);
        const bool fits = size >= SMALLEST_PACKET && size <= header.largest_packet_size && offset + size <= file.Size();
        if (!fits || !file.Read(start, &packet, sizeof(packet)))
        {
            return false;
        }
        const VideoPacket entry = {offset, size, time};
        m_packets.push_back(entry);
        first_frames.push_back(frames);
        frames += FrameCount(packet);
        time += packet.milliseconds;
        offset += size;
        size = packet.next_packet_size;
    }
    // Only sound says how long a packet is: without it the pictures share the time
    for (size_t i = 0; i < m_packets.size() && header.track_count == 0 && frames > 0; i++)
    {
        m_packets[i].start = (unsigned int)(first_frames[i] * m_milliseconds / frames);
    }
    return true;
}

unsigned int VideoIndex::LargestPacket() const
{
    unsigned int largest = 0;
    for (size_t i = 0; i < m_packets.size(); i++)
    {
        largest = std::max(largest, m_packets[i].size);
    }
    return largest;
}

size_t VideoIndex::PacketAt(unsigned int milliseconds) const
{
    const std::vector<VideoPacket>::const_iterator next = std::upper_bound(m_packets.begin(), m_packets.end(), milliseconds, starts_after);
    return (next == m_packets.begin()) ? 0 : next - m_packets.begin() - 1;
}
