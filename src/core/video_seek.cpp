#include "video_seek.h"
#include "video_packet.h"
#include <algorithm>

static const size_t FIRST_PACKET_START = 4096; // Has all that describes the video
static const size_t MAX_SEARCHED = 32;         // Packets, half a megabyte each
static const size_t NO_FRAME = (size_t)-1;

bool VideoSeeker::ReadPart(unsigned long long offset, size_t size, std::string &data)
{
    data.assign(size, '\0');
    return size > 0 && m_file.Read(offset, &data[0], size);
}

// Times are from the packet's start, and can be before it
static size_t first_key_from(const std::vector<VideoFrame> &frames, long long time)
{
    for (size_t i = 0; i < frames.size(); i++)
    {
        if (frames[i].is_key && frames[i].time >= time)
        {
            return i;
        }
    }
    return NO_FRAME;
}

static size_t last_key_up_to(const std::vector<VideoFrame> &frames, long long time)
{
    for (size_t i = frames.size(); i > 0; i--)
    {
        if (frames[i - 1].is_key && frames[i - 1].time <= time)
        {
            return i - 1;
        }
    }
    return NO_FRAME;
}

bool VideoSeeker::Find(unsigned int milliseconds, int step, VideoStart &start)
{
    const std::vector<VideoPacket> &packets = m_index.Packets();
    std::string data;
    if (packets.empty() || !ReadPart(0, std::min((size_t)packets[0].size, FIRST_PACKET_START), data))
    {
        return false;
    }
    const VideoPacketData first(data);
    size_t at = m_index.PacketAt(milliseconds);
    for (size_t i = 0; i < MAX_SEARCHED && at < packets.size(); i++, at += step)
    {
        if (!ReadPart(packets[at].offset, packets[at].size, data))
        {
            return false;
        }
        const VideoPacketData packet = (at == 0) ? VideoPacketData(data) : VideoPacketData(data, first);
        const long long time = (long long)milliseconds - packets[at].start;
        const size_t frame = (step > 0) ? first_key_from(packet.Frames(), time) : last_key_up_to(packet.Frames(), time);
        if (frame != NO_FRAME)
        {
            start.first_packet = packet.StartAt(frame, first);
            start.next_packet = at + 1;
            start.milliseconds = packets[at].start + packet.Frames()[frame].time;
            return true;
        }
    }
    return false;
}

bool VideoSeeker::FindAfter(unsigned int milliseconds, VideoStart &start)
{
    return Find(milliseconds, 1, start);
}

bool VideoSeeker::FindBefore(unsigned int milliseconds, VideoStart &start)
{
    return Find(milliseconds, -1, start);
}
