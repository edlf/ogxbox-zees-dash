#ifndef DR_LIBS_H_
#define DR_LIBS_H_

// The three with the same choices everywhere. The Xbox's CPU has no SSE2.

#define DR_MP3_NO_STDIO
#define DR_MP3_NO_SIMD
#define DR_FLAC_NO_STDIO
#define DR_FLAC_NO_SIMD
#define DR_FLAC_NO_OGG
#define DR_WAV_NO_STDIO

#include "dr_flac.h"
#include "dr_mp3.h"
#include "dr_wav.h"

#endif // DR_LIBS_H_
