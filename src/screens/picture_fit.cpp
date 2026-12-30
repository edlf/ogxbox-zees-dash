#include "picture_fit.h"

FitSize PictureOnScreen(const Layout &layout, const PictureSize &picture)
{
    const FitSize size = {picture.width / PixelWidth(layout), (FLOAT)picture.height};
    return size;
}

FLOAT ScaleToFit(const FitSize &size, const FitSize &room)
{
    const FLOAT fit_x = room.width / size.width;
    const FLOAT fit_y = room.height / size.height;
    return (fit_x < fit_y) ? fit_x : fit_y;
}
