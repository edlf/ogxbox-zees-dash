#ifndef FLAC_ENCODER_H_
#define FLAC_ENCODER_H_

// Makes FLAC files from an audio CD's sound: 44100 Hz, stereo, 16 bits. No XDK headers.

#include "byte_stream.h"
#include "flac_subframe.h"
#include "md5.h"
#include <string>
#include <vector>

const int FLAC_CHANNELS = 2;

class FlacEncoder
{
  public:
    // Everything but the header goes to frames. tags are "TITLE=..." in UTF-8.
    FlacEncoder(ByteSink &frames, const std::vector<std::string> &tags);

    // What the file starts with. It's as long as this from the beginning, but only
    // right after Finish().
    std::string Header() const;
    // Left and right in turn. count is of one channel. False once frames is.
    bool Write(const int16_t *samples, size_t count);
    // The last samples
    bool Finish();

  private:
    enum Channel
    {
        CHANNEL_LEFT,
        CHANNEL_RIGHT,
        CHANNEL_MIDDLE, // Between both
        CHANNEL_SIDE,   // How far they are apart
        CHANNEL_COUNT
    };
    // Two channels both can be made from, and FLAC's number for them
    struct ChannelPair
    {
        Channel first;
        Channel second;
        uint32_t code;
    };

    bool WriteFrame();
    const ChannelPair &BestPair() const;
    void PutFrameHeader(const ChannelPair &pair);

    ByteSink &m_frames;
    std::vector<std::string> m_tags;
    std::vector<int32_t> m_samples[CHANNEL_COUNT]; // Of the next frame
    FlacSubframe m_subframes[CHANNEL_COUNT];
    BitWriter m_bits;
    Md5 m_md5; // Of all samples, for the header
    uint64_t m_sample_count;
    uint32_t m_frame_count;
    size_t m_smallest_frame;
    size_t m_largest_frame;
};

#endif // FLAC_ENCODER_H_
