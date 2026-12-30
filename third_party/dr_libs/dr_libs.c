#include <stdlib.h>
// The Xbox's runtime has no functions for them, which Debug would call
#pragma intrinsic(_byteswap_ushort, _byteswap_ulong, _byteswap_uint64)

#define DR_MP3_IMPLEMENTATION
#define DR_FLAC_IMPLEMENTATION
#define DR_WAV_IMPLEMENTATION
#include "dr_libs.h"
