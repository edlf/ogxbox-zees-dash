#ifndef STB_VORBIS_CONFIG_H_
#define STB_VORBIS_CONFIG_H_

// stb_vorbis with the same choices everywhere: it's given the data, and reads no
// files. stb_vorbis_build.c has the code.

#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PULLDATA_API
#define STB_VORBIS_NO_INTEGER_CONVERSION

#ifndef STB_VORBIS_BUILD
#define STB_VORBIS_HEADER_ONLY
#endif

#include "stb_vorbis.c"

#endif // STB_VORBIS_CONFIG_H_
