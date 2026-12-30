#ifndef VIDEO_BUILDER_H_
#define VIDEO_BUILDER_H_

#include "byte_stream.h"
#include "video_packet.h"
#include <string.h>

// An .xmv file in memory
class VideoBuilder : public ByteSource
{
  public:
    static const unsigned int MILLISECONDS = 61500;

    explicit VideoBuilder(uint16_t track_count = 0) : m_track_count(track_count)
    {
    }
    // K is a picture that doesn't need others, any other letter one that does. Each is
    // 100 ms after the one before.
    void AddPacket(const std::string &pictures, uint32_t milliseconds = 0, const std::string &sound = "")
    {
        std::string data = m_packets.empty() ? Number(SETTINGS) : "";
        for (size_t i = 0; i < pictures.size(); i++)
        {
            data += Number(100u << 17 | 1) + Number(pictures[i] == 'K' ? 0 : 0x80000000) + std::string(4, pictures[i]);
        }
        const uint32_t settings = m_packets.empty() ? 0x80000000 : 0;
        const std::string sizes = (m_track_count > 0) ? Number((uint32_t)sound.size()) : "";
        m_packets.push_back(Number((uint32_t)(sizes.size() + data.size()) | (uint32_t)pictures.size() << 23 | settings) + Number(milliseconds) + sizes +
                            data + sound);
    }
    void Finish()
    {
        const VideoTrack track = {1, 1, 1000, 8}; // A byte each millisecond
        VideoFileHeader header = {0, 0, 0, {'x', 'o', 'b', 'X'}, 4, 320, 240, MILLISECONDS, m_track_count, 0};
        const std::string tracks = (m_track_count > 0) ? std::string((const char *)&track, sizeof(track)) : "";
        header.packet_size = (uint32_t)(sizeof(header) + tracks.size()) + PacketSize(0);
        header.next_packet_size = PacketSize(1);
        header.largest_packet_size = 1000;
        data = std::string((const char *)&header, sizeof(header)) + tracks;
        for (size_t i = 0; i < m_packets.size(); i++)
        {
            data += Number(PacketSize(i + 1)) + m_packets[i];
        }
    }
    unsigned long long Size() const override
    {
        return data.size();
    }
    bool Read(unsigned long long offset, void *to, size_t size) override
    {
        if (offset + size > data.size())
        {
            return false;
        }
        memcpy(to, data.data() + offset, size);
        return true;
    }

    std::string data;

  private:
    static const uint32_t SETTINGS = 0x12345678;

    static std::string Number(uint32_t number)
    {
        return std::string((const char *)&number, sizeof(number));
    }
    // 0 after the last
    uint32_t PacketSize(size_t index) const
    {
        return (index < m_packets.size()) ? (uint32_t)(sizeof(uint32_t) + m_packets[index].size()) : 0;
    }

    uint16_t m_track_count;
    std::vector<std::string> m_packets; // Without the size of the next
};

#endif // VIDEO_BUILDER_H_
