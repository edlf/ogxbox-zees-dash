#ifndef XBE_EDIT_H_
#define XBE_EDIT_H_

// Changes to an .xbe, which only a modded Xbox runs afterwards: its signature
// doesn't fit any more. No XDK headers.

#include <stddef.h>
#include <string>

const size_t XBE_TITLE_MAX = 40;

// In the start of the file, see XBE_HEADER_READ_SIZE. False if it isn't an xbe.
bool SetXbeTitle(unsigned char *data, size_t size, const std::string &title);
#endif // XBE_EDIT_H_
