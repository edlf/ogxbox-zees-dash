#ifndef VIDEO_FILE_H_
#define VIDEO_FILE_H_

// The packets of an .xmv video. No XDK headers.

#include "byte_stream.h"
#include <vector>

struct VideoPacket
{
    unsigned long long offset;
    unsigned int size;
    unsigned int start; // Milliseconds
};

class VideoIndex
{
  public:
    VideoIndex() : m_milliseconds(0)
    {
    }
    // False if it isn't a video or part of it is missing, like when it's still being
    // copied. The XDK's decoder overwrites memory with those.
    bool Read(ByteSource &file);
    const std::vector<VideoPacket> &Packets() const
    {
        return m_packets;
    }
    unsigned int Milliseconds() const
    {
        return m_milliseconds;
    }
    unsigned int LargestPacket() const;
    // The one that is shown at that time
    size_t PacketAt(unsigned int milliseconds) const;

  private:
    bool ReadPackets(ByteSource &file);

    std::vector<VideoPacket> m_packets;
    unsigned int m_milliseconds;
};

#endif // VIDEO_FILE_H_
