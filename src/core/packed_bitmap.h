#ifndef PACKED_BITMAP_H_
#define PACKED_BITMAP_H_

// Turns an xbe's title image (an XPR0 texture) into a .bmp a PC can show.
// Some are one already. No XDK headers.

#include <vector>

// Empty for a format titles don't use
std::vector<unsigned char> MakeBitmapOfPacked(const std::vector<unsigned char> &packed);

#endif // PACKED_BITMAP_H_
