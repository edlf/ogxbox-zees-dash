#ifndef VIDEO_READER_H_
#define VIDEO_READER_H_

#include <xtl.h>
#include <dsound.h>
#include <xmv.h>
#include "video_seek.h"
#include <string>

// Gives the XDK's decoder the packets of a video that doesn't begin at the file's
// start. Has to stay until the decoder is closed.
class VideoReader
{
  public:
    VideoReader();
    ~VideoReader();

    // NULL if it doesn't work
    XMVDecoder *Open(const std::string &path, const VideoIndex &index, const VideoStart &start);

  private:
    static const int BUFFER_COUNT = 2; // One is loaded while the other plays

    VideoReader(const VideoReader &);
    VideoReader &operator=(const VideoReader &);

    static HRESULT CALLBACK GetNext(DWORD reader, void **packet, DWORD *size);
    static HRESULT CALLBACK ReleasePrevious(DWORD reader, LONGLONG offset, DWORD size);
    bool MakeBuffers(size_t size);
    // Into the buffer that isn't playing
    HRESULT LoadNext();

    HANDLE m_file;
    OVERLAPPED m_reading;
    std::vector<VideoPacket> m_packets;
    size_t m_next;
    BYTE *m_buffers[BUFFER_COUNT];
    DWORD m_sizes[BUFFER_COUNT];
    int m_loading; // The buffer the decoder gets next
    bool m_is_reading;
};

#endif // VIDEO_READER_H_
