#ifndef XBOX_D3D8_H_
#define XBOX_D3D8_H_

// The Xbox's Direct3D 8, as far as the dashboard draws with it, on Direct3D 9

#include <windows.h>
#include <d3d9.h>
#include <vector>

#define D3DPRESENTFLAG_WIDESCREEN 0x00000010
#define D3DPRESENTFLAG_PROGRESSIVE 0x00000040
#define D3DTEXTURE_ALIGNMENT 128

const D3DFORMAT D3DFMT_LIN_X8R8G8B8 = D3DFMT_X8R8G8B8;
const D3DFORMAT D3DFMT_LIN_D16 = D3DFMT_D16;

// The device keeps these for itself, Windows has nothing like them
const D3DRENDERSTATETYPE D3DRS_FIRST_XBOX_ONLY = (D3DRENDERSTATETYPE)0x1000;
const D3DRENDERSTATETYPE D3DRS_YUVENABLE = (D3DRENDERSTATETYPE)0x1000;

// Direct3D 9 has these as sampler states
const DWORD FIRST_SAMPLER_STATE = 0x1000;
const D3DTEXTURESTAGESTATETYPE D3DTSS_ADDRESSU = (D3DTEXTURESTAGESTATETYPE)(FIRST_SAMPLER_STATE + D3DSAMP_ADDRESSU);
const D3DTEXTURESTAGESTATETYPE D3DTSS_ADDRESSV = (D3DTEXTURESTAGESTATETYPE)(FIRST_SAMPLER_STATE + D3DSAMP_ADDRESSV);
const D3DTEXTURESTAGESTATETYPE D3DTSS_MAGFILTER = (D3DTEXTURESTAGESTATETYPE)(FIRST_SAMPLER_STATE + D3DSAMP_MAGFILTER);
const D3DTEXTURESTAGESTATETYPE D3DTSS_MINFILTER = (D3DTEXTURESTAGESTATETYPE)(FIRST_SAMPLER_STATE + D3DSAMP_MINFILTER);
const D3DTEXTURESTAGESTATETYPE D3DTSS_MIPFILTER = (D3DTEXTURESTAGESTATETYPE)(FIRST_SAMPLER_STATE + D3DSAMP_MIPFILTER);

typedef D3DLIGHT9 D3DLIGHT8;
typedef D3DMATERIAL9 D3DMATERIAL8;

class IDirect3DSurface8
{
  public:
    // Takes over the caller's reference
    explicit IDirect3DSurface8(IDirect3DSurface9 *surface) : m_surface(surface)
    {
    }
    HRESULT GetDesc(D3DSURFACE_DESC *description)
    {
        return m_surface->GetDesc(description);
    }
    IDirect3DSurface9 *Windows() const
    {
        return m_surface;
    }
    void Release()
    {
        m_surface->Release();
        delete this;
    }

  private:
    IDirect3DSurface9 *m_surface;
};

// As the graphics chip has it, and what Windows needs. Can be cleared with
// memset() before it has a texture.
struct D3DTexture
{
    DWORD Common;
    DWORD Data;
    DWORD Lock;
    DWORD Format;
    DWORD Size;

    IDirect3DTexture9 *windows_texture;
    UINT width;
    UINT height;
    bool is_addressed_in_pixels;
    DWORD *locked_pixels;

    // Makes the texture of what the chip would read there
    void Register(void *pixels);
    // Only called before the pixels go: the texture goes too
    void BlockUntilNotBusy();
    HRESULT LockRect(UINT level, D3DLOCKED_RECT *locked, const RECT *area, DWORD flags);
    HRESULT UnlockRect(UINT level);
    HRESULT GetSurfaceLevel(UINT level, IDirect3DSurface8 **surface);
    void Release();
};
typedef D3DTexture IDirect3DTexture8;

class IDirect3DVertexBuffer8
{
  public:
    explicit IDirect3DVertexBuffer8(IDirect3DVertexBuffer9 *buffer) : m_buffer(buffer)
    {
    }
    HRESULT Lock(UINT offset, UINT size, BYTE **data, DWORD flags)
    {
        return m_buffer->Lock(offset, size, (void **)data, flags);
    }
    void Unlock()
    {
        m_buffer->Unlock();
    }
    IDirect3DVertexBuffer9 *Windows() const
    {
        return m_buffer;
    }
    void Release()
    {
        m_buffer->Release();
        delete this;
    }

  private:
    IDirect3DVertexBuffer9 *m_buffer;
};

class IDirect3DIndexBuffer8
{
  public:
    explicit IDirect3DIndexBuffer8(IDirect3DIndexBuffer9 *buffer) : m_buffer(buffer)
    {
    }
    HRESULT Lock(UINT offset, UINT size, BYTE **data, DWORD flags)
    {
        return m_buffer->Lock(offset, size, (void **)data, flags);
    }
    void Unlock()
    {
        m_buffer->Unlock();
    }
    IDirect3DIndexBuffer9 *Windows() const
    {
        return m_buffer;
    }
    void Release()
    {
        m_buffer->Release();
        delete this;
    }

  private:
    IDirect3DIndexBuffer9 *m_buffer;
};

class IDirect3DDevice8
{
  public:
    explicit IDirect3DDevice8(IDirect3DDevice9Ex *device);
    void Release();

    HRESULT Clear(DWORD count, const D3DRECT *areas, DWORD flags, D3DCOLOR color, float z, DWORD stencil);
    // Also handles the window's messages
    HRESULT Present(const RECT *source, const RECT *target, HWND window, const RGNDATA *dirty);
    // The one that was shown last, whatever the index
    HRESULT GetBackBuffer(INT index, D3DBACKBUFFER_TYPE type, IDirect3DSurface8 **surface);
    HRESULT GetRenderTarget(IDirect3DSurface8 **surface);
    HRESULT SetRenderTarget(IDirect3DSurface8 *target, IDirect3DSurface8 *depth);

    HRESULT CreateTexture(UINT width, UINT height, UINT levels, DWORD usage, D3DFORMAT format, DWORD pool, IDirect3DTexture8 **texture);
    HRESULT CreateDepthStencilSurface(UINT width, UINT height, D3DFORMAT format, D3DMULTISAMPLE_TYPE samples, IDirect3DSurface8 **surface);
    HRESULT CreateVertexBuffer(UINT size, DWORD usage, DWORD format, DWORD pool, IDirect3DVertexBuffer8 **buffer);
    HRESULT CreateIndexBuffer(UINT size, DWORD usage, D3DFORMAT format, DWORD pool, IDirect3DIndexBuffer8 **buffer);

    HRESULT SetRenderState(D3DRENDERSTATETYPE state, DWORD value);
    HRESULT SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE state, DWORD value);
    HRESULT SetTexture(DWORD stage, IDirect3DTexture8 *texture);
    // Only vertex formats
    HRESULT SetVertexShader(DWORD format);
    HRESULT SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX *matrix);
    HRESULT SetLight(DWORD index, const D3DLIGHT8 *light);
    HRESULT LightEnable(DWORD index, BOOL is_on);
    HRESULT SetMaterial(const D3DMATERIAL8 *material);
    HRESULT SetStreamSource(UINT stream, IDirect3DVertexBuffer8 *buffer, UINT stride);
    HRESULT SetIndices(IDirect3DIndexBuffer8 *buffer, UINT first_vertex);

    HRESULT DrawPrimitiveUP(D3DPRIMITIVETYPE type, UINT count, const void *vertices, UINT stride);
    HRESULT DrawIndexedPrimitive(D3DPRIMITIVETYPE type, UINT lowest_index, UINT vertex_count, UINT first_index, UINT count);

    // For a TV's picture
    void SetFlickerFilter(DWORD)
    {
    }
    void SetSoftDisplayFilter(BOOL)
    {
    }

  private:
    // With the texture's coordinates from 0 to 1
    const void *InTextureSizes(const void *vertices, UINT vertex_count, UINT stride);

    IDirect3DDevice9Ex *m_device;
    IDirect3DTexture8 *m_texture;
    DWORD m_vertex_format;
    UINT m_first_vertex;
    std::vector<BYTE> m_scaled_vertices;
};

class IDirect3D8
{
  public:
    explicit IDirect3D8(IDirect3D9Ex *direct3d) : m_direct3d(direct3d)
    {
    }
    // Opens the window
    HRESULT CreateDevice(UINT adapter, D3DDEVTYPE type, HWND window, DWORD flags, D3DPRESENT_PARAMETERS *parameters, IDirect3DDevice8 **device);
    void Release()
    {
        m_direct3d->Release();
        delete this;
    }

  private:
    IDirect3D9Ex *m_direct3d;
};

IDirect3D8 *Direct3DCreate8(UINT version);

typedef IDirect3D8 *LPDIRECT3D8;
typedef IDirect3DDevice8 *LPDIRECT3DDEVICE8;
typedef IDirect3DTexture8 *LPDIRECT3DTEXTURE8;
typedef IDirect3DSurface8 *LPDIRECT3DSURFACE8;
typedef IDirect3DVertexBuffer8 *LPDIRECT3DVERTEXBUFFER8;
typedef IDirect3DIndexBuffer8 *LPDIRECT3DINDEXBUFFER8;

#define D3DX_PI 3.141592654f
#define D3DX_FILTER_NONE 1
#define D3DX_FILTER_LINEAR 3
#define D3DX_FILTER_TRIANGLE 4

struct D3DXVECTOR4
{
    D3DXVECTOR4()
    {
    }
    D3DXVECTOR4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_)
    {
    }
    float x, y, z, w;
};

struct D3DXMATRIX : public D3DMATRIX
{
    D3DXMATRIX operator*(const D3DXMATRIX &other) const;
};

void D3DXMatrixRotationX(D3DXMATRIX *matrix, float angle);
void D3DXMatrixRotationY(D3DXMATRIX *matrix, float angle);
void D3DXMatrixTranslation(D3DXMATRIX *matrix, float x, float y, float z);
void D3DXMatrixPerspectiveFovLH(D3DXMATRIX *matrix, float field_of_view, float aspect, float nearest, float farthest);

// Whatever Windows can read, stretched to width and height
HRESULT D3DXCreateTextureFromFileInMemoryEx(IDirect3DDevice8 *device, const void *data, UINT size, UINT width, UINT height, UINT levels, DWORD usage,
                                            D3DFORMAT format, DWORD pool, DWORD filter, DWORD level_filter, D3DCOLOR color_key, void *info,
                                            PALETTEENTRY *palette, IDirect3DTexture8 **texture);
HRESULT D3DXCreateTextureFromFileEx(IDirect3DDevice8 *device, LPCSTR path, UINT width, UINT height, UINT levels, DWORD usage, D3DFORMAT format, DWORD pool,
                                    DWORD filter, DWORD level_filter, D3DCOLOR color_key, void *info, PALETTEENTRY *palette, IDirect3DTexture8 **texture);

#endif // XBOX_D3D8_H_
