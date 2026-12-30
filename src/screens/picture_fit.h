#ifndef PICTURE_FIT_H_
#define PICTURE_FIT_H_

#include "layout.h"
#include "picture_size.h"
#include <xtl.h>

// In layout pixels
struct FitSize
{
    FLOAT width;
    FLOAT height;
};

// A picture with square pixels, as the screen shows it
FitSize PictureOnScreen(const Layout &layout, const PictureSize &picture);
// How much larger it can be to just fit into room
FLOAT ScaleToFit(const FitSize &size, const FitSize &room);

#endif // PICTURE_FIT_H_
