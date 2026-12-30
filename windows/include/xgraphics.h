#ifndef XGRAPHICS_H_
#define XGRAPHICS_H_

#include <xtl.h>

// Copies as it is: only whole textures, and locked ones aren't swizzled here
void XGSwizzleRect(const void *source, DWORD pitch, const RECT *source_area, void *target, DWORD width, DWORD height, const POINT *place, DWORD pixel_bytes);
// As a .bmp
HRESULT XGWriteSurfaceToFile(IDirect3DSurface8 *surface, const char *path);

#endif // XGRAPHICS_H_
