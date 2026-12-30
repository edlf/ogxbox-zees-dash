#ifndef XMV_H_
#define XMV_H_

#include <xtl.h>

// Only what video.h needs: nothing on Windows decodes the Xbox's videos, see
// no_video.cpp
class XMVDecoder;

struct XMVVIDEO_DESC
{
    DWORD Width;
    DWORD Height;
    DWORD AudioStreamCount;
};

#endif // XMV_H_
