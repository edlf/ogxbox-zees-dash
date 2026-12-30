#ifndef PC_DIRECT3D_H_
#define PC_DIRECT3D_H_

#include <xtl.h>

// Direct3D 9's device, for what is made without the Xbox's one. NULL before it's there.
IDirect3DDevice9 *PcDirect3DDevice();
// One Windows and the program can write to. NULL if it doesn't work.
IDirect3DTexture9 *CreatePcTexture(UINT width, UINT height, D3DFORMAT format);

#endif // PC_DIRECT3D_H_
