#ifndef VIDEO_SEEK_H_
#define VIDEO_SEEK_H_

// Where an .xmv video can go on after a skip. No XDK headers.

#include "video_file.h"
#include <string>

struct VideoStart
{
    std::string first_packet; // Of a video that begins there
    size_t next_packet;       // In the index
    unsigned int milliseconds;
};

class VideoSeeker
{
  public:
    // Both have to stay
    VideoSeeker(ByteSource &file, const VideoIndex &index) : m_file(file), m_index(index)
    {
    }
    // The first picture that doesn't need others, from that time on. False if there is
    // none near.
    bool FindAfter(unsigned int milliseconds, VideoStart &start);
    // The last one up to that time
    bool FindBefore(unsigned int milliseconds, VideoStart &start);

  private:
    bool ReadPart(unsigned long long offset, size_t size, std::string &data);
    bool Find(unsigned int milliseconds, int step, VideoStart &start);

    ByteSource &m_file;
    const VideoIndex &m_index;
};

#endif // VIDEO_SEEK_H_
