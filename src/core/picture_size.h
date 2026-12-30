#ifndef PICTURE_SIZE_H_
#define PICTURE_SIZE_H_

// How large a picture is, read from its first bytes: unpacking it to find out
// could take more memory than there is. No XDK headers.

#include <stddef.h>

struct PictureSize
{
    unsigned int width;
    unsigned int height;
};

// A .png, .jpg, .bmp, .dds or .tga. False if it's something else, or damaged.
bool ReadPictureSize(const unsigned char *data, size_t size, PictureSize &picture);

#endif // PICTURE_SIZE_H_
