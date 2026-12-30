#include "packed_textures.h"
#include "pc_direct3d.h"
#include <xgraphics.h>
#include <stdio.h>

HRESULT D3DTexture::LockRect(UINT, D3DLOCKED_RECT *locked, const RECT *, DWORD)
{
    locked_pixels = new DWORD[width * height];
    locked->pBits = locked_pixels;
    locked->Pitch = width * sizeof(DWORD);
    return D3D_OK;
}

HRESULT D3DTexture::UnlockRect(UINT)
{
    D3DLOCKED_RECT pc_locked;
    const HRESULT result = windows_texture->LockRect(0, &pc_locked, NULL, D3DLOCK_DISCARD);
    for (UINT y = 0; y < height && SUCCEEDED(result); y++)
    {
        memcpy((BYTE *)pc_locked.pBits + y * pc_locked.Pitch, locked_pixels + y * width, width * sizeof(DWORD));
    }
    windows_texture->UnlockRect(0);
    delete[] locked_pixels;
    locked_pixels = NULL;
    return result;
}

HRESULT D3DTexture::GetSurfaceLevel(UINT level, IDirect3DSurface8 **surface)
{
    IDirect3DSurface9 *pc_surface = NULL;
    const HRESULT result = windows_texture->GetSurfaceLevel(level, &pc_surface);
    *surface = SUCCEEDED(result) ? new IDirect3DSurface8(pc_surface) : NULL;
    return result;
}

void D3DTexture::Release()
{
    windows_texture->Release();
    delete this;
}

void D3DTexture::BlockUntilNotBusy()
{
    if (windows_texture != NULL)
    {
        windows_texture->Release();
        windows_texture = NULL;
    }
}

struct PcFormat
{
    unsigned int pixels; // A PackedPixels
    D3DFORMAT format;
    unsigned int row_height;  // Pixels a row of blocks is high, 1 for plain pixels
    unsigned int block_bytes; // Of a block, or a pixel
};

static const PcFormat g_Formats[] = {
    {PACKED_L8, D3DFMT_L8, 1, 1},
    {PACKED_A1R5G5B5, D3DFMT_A1R5G5B5, 1, 2},
    {PACKED_X1R5G5B5, D3DFMT_X1R5G5B5, 1, 2},
    {PACKED_A4R4G4B4, D3DFMT_A4R4G4B4, 1, 2},
    {PACKED_R5G6B5, D3DFMT_R5G6B5, 1, 2},
    {PACKED_A8R8G8B8, D3DFMT_A8R8G8B8, 1, 4},
    {PACKED_X8R8G8B8, D3DFMT_X8R8G8B8, 1, 4},
    {PACKED_DXT1, D3DFMT_DXT1, 4, 8},
    {PACKED_DXT3, D3DFMT_DXT3, 4, 16},
    {PACKED_DXT5, D3DFMT_DXT5, 4, 16},
    {PACKED_LINEAR_A1R5G5B5, D3DFMT_A1R5G5B5, 1, 2},
    {PACKED_LINEAR_R5G6B5, D3DFMT_R5G6B5, 1, 2},
    {PACKED_LINEAR_A8R8G8B8, D3DFMT_A8R8G8B8, 1, 4},
    {PACKED_LINEAR_L8, D3DFMT_L8, 1, 1},
    {PACKED_A8, D3DFMT_A8, 1, 1},
    {PACKED_A8L8, D3DFMT_A8L8, 1, 2},
    {PACKED_LINEAR_X1R5G5B5, D3DFMT_X1R5G5B5, 1, 2},
    {PACKED_LINEAR_A4R4G4B4, D3DFMT_A4R4G4B4, 1, 2},
    {PACKED_LINEAR_X8R8G8B8, D3DFMT_X8R8G8B8, 1, 4},
};

// ListPackedTextures() only lets these through
static const PcFormat &pc_format_of(unsigned int pixels)
{
    size_t i = 0;
    while (g_Formats[i].pixels != pixels)
    {
        i++;
    }
    return g_Formats[i];
}

static void copy_swizzled(const PackedTexture &texture, const BYTE *source, size_t pixel_bytes, const D3DLOCKED_RECT &target)
{
    for (size_t y = 0; y < texture.height; y++)
    {
        BYTE *const row = (BYTE *)target.pBits + y * target.Pitch;
        for (size_t x = 0; x < texture.width; x++)
        {
            memcpy(row + x * pixel_bytes, source + SwizzledIndex(x, y, texture) * pixel_bytes, pixel_bytes);
        }
    }
}

static void copy_rows(const BYTE *source, size_t source_pitch, UINT row_count, const D3DLOCKED_RECT &target)
{
    const size_t row_bytes = min(source_pitch, (size_t)target.Pitch);
    for (UINT i = 0; i < row_count; i++)
    {
        memcpy((BYTE *)target.pBits + i * target.Pitch, source + i * source_pitch, row_bytes);
    }
}

void D3DTexture::Register(void *pixels)
{
    const PackedTexture packed = DescribePackedTexture(Format, Size);
    const PcFormat &format = pc_format_of(packed.pixels);
    D3DLOCKED_RECT locked;
    width = packed.width;
    height = packed.height;
    is_addressed_in_pixels = packed.is_linear;
    windows_texture = CreatePcTexture(width, height, format.format);
    if (windows_texture == NULL || FAILED(windows_texture->LockRect(0, &locked, NULL, D3DLOCK_DISCARD)))
    {
        return;
    }
    const bool is_in_blocks = format.row_height > 1;
    if (packed.is_linear || is_in_blocks)
    {
        const UINT row_count = height / format.row_height;
        copy_rows((const BYTE *)pixels, packed.byte_count / row_count, row_count, locked);
    }
    else
    {
        copy_swizzled(packed, (const BYTE *)pixels, format.block_bytes, locked);
    }
    windows_texture->UnlockRect(0);
}

void XGSwizzleRect(const void *source, DWORD, const RECT *, void *target, DWORD width, DWORD height, const POINT *, DWORD pixel_bytes)
{
    memcpy(target, source, width * height * pixel_bytes);
}

static bool write_bitmap(const D3DSURFACE_DESC &size, const D3DLOCKED_RECT &pixels, const char *path)
{
    BITMAPINFOHEADER picture = {sizeof(picture)};
    picture.biWidth = size.Width;
    picture.biHeight = -(LONG)size.Height; // From the top
    picture.biPlanes = 1;
    picture.biBitCount = 32;
    BITMAPFILEHEADER header = {0};
    header.bfType = 'B' | ('M' << 8);
    header.bfOffBits = sizeof(header) + sizeof(picture);
    header.bfSize = header.bfOffBits + size.Width * size.Height * sizeof(DWORD);

    HANDLE file = CreateFile(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
    {
        return false;
    }
    DWORD written = 0;
    bool is_written = WriteFile(file, &header, sizeof(header), &written, NULL) && WriteFile(file, &picture, sizeof(picture), &written, NULL);
    for (UINT y = 0; y < size.Height && is_written; y++)
    {
        is_written = WriteFile(file, (const BYTE *)pixels.pBits + y * pixels.Pitch, size.Width * sizeof(DWORD), &written, NULL) != FALSE;
    }
    CloseHandle(file);
    return is_written;
}

HRESULT XGWriteSurfaceToFile(IDirect3DSurface8 *surface, const char *path)
{
    D3DSURFACE_DESC size;
    IDirect3DSurface9 *copy = NULL;
    D3DLOCKED_RECT locked;
    surface->GetDesc(&size);
    if (FAILED(PcDirect3DDevice()->CreateOffscreenPlainSurface(size.Width, size.Height, size.Format, D3DPOOL_SYSTEMMEM, &copy, NULL)))
    {
        return E_FAIL;
    }
    bool is_written = false;
    if (SUCCEEDED(PcDirect3DDevice()->GetRenderTargetData(surface->Windows(), copy)) && SUCCEEDED(copy->LockRect(&locked, NULL, D3DLOCK_READONLY)))
    {
        is_written = write_bitmap(size, locked, path);
        copy->UnlockRect();
    }
    copy->Release();
    return is_written ? D3D_OK : E_FAIL;
}
