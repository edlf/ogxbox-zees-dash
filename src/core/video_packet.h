#ifndef VIDEO_PACKET_H_
#define VIDEO_PACKET_H_

// What is in an .xmv video's packets: some pictures and the sound that goes with
// them. Numbers are little-endian like the console's. No XDK headers.

#include <stdint.h>
#include <string>
#include <vector>

const char VIDEO_MAGIC[] = "xobX";

// At the start of the file, before the first packet's own header
struct VideoFileHeader
{
    uint32_t next_packet_size; // As in the first packet
    uint32_t packet_size;      // The first one's, with this
    uint32_t largest_packet_size;
    char magic[4];
    uint32_t version;
    uint32_t width;
    uint32_t height;
    uint32_t milliseconds;
    uint16_t track_count; // Of sound, then each one's VideoTrack
    uint16_t unknown;
};

struct VideoTrack
{
    uint16_t format;
    uint16_t channels;
    uint32_t samples_per_second;
    uint32_t bits;
};

struct VideoPacketHeader
{
    uint32_t next_packet_size; // 0 in the last
    uint32_t pictures;         // Their size, the tracks' sizes too, and how many there are
    uint32_t milliseconds;
};

// With the tracks
size_t VideoHeaderSize(const VideoFileHeader &header);
unsigned int FrameCount(const VideoPacketHeader &packet);

// A picture, in milliseconds from the packet's start
struct VideoFrame
{
    size_t offset; // In the packet
    unsigned int time;
    bool is_key; // It doesn't need the ones before it
};

// A whole packet
class VideoPacketData
{
  public:
    // The file's first packet, or one with the first one's tracks
    explicit VideoPacketData(const std::string &first);
    VideoPacketData(const std::string &data, const VideoPacketData &first);

    // Empty if it's damaged
    const std::vector<VideoFrame> &Frames() const
    {
        return m_frames;
    }
    // A first packet of a video that begins with that picture and its sound
    std::string StartAt(size_t frame, const VideoPacketData &first) const;

  private:
    void ReadFrames();
    uint32_t MillisecondsFrom(size_t frame) const;
    // The parts of the packet
    size_t PicturesStart() const;
    size_t SoundStart() const;
    size_t SoundSize() const;
    // The size of a track's sound, with flags
    uint32_t SoundEntry(size_t track) const;

    std::string m_data;
    std::string m_file_header; // The first one's
    std::vector<VideoTrack> m_tracks;
    std::string m_settings; // Of the pictures, only in the first
    size_t m_start;         // Of the packet's own header
    VideoPacketHeader m_header;
    std::vector<VideoFrame> m_frames;
};

#endif // VIDEO_PACKET_H_
