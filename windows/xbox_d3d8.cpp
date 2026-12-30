#include "dashboard_window.h"
#include "pc_direct3d.h"

static const DWORD HIDDEN_FRAME_MS = 16;
static const UINT TEXTURE_PLACE_SIZE = 2 * sizeof(float); // At the end of a vertex

static IDirect3DDevice9Ex *g_Device = NULL;

IDirect3DDevice9 *PcDirect3DDevice()
{
    return g_Device;
}

IDirect3D8 *Direct3DCreate8(UINT)
{
    IDirect3D9Ex *direct3d = NULL;
    return SUCCEEDED(Direct3DCreate9Ex(D3D_SDK_VERSION, &direct3d)) ? new IDirect3D8(direct3d) : NULL;
}

HRESULT IDirect3D8::CreateDevice(UINT adapter, D3DDEVTYPE type, HWND, DWORD flags, D3DPRESENT_PARAMETERS *parameters, IDirect3DDevice8 **device)
{
    D3DPRESENT_PARAMETERS pc_parameters = {0};
    pc_parameters.BackBufferWidth = parameters->BackBufferWidth;
    pc_parameters.BackBufferHeight = parameters->BackBufferHeight;
    pc_parameters.BackBufferFormat = parameters->BackBufferFormat;
    pc_parameters.BackBufferCount = 1;
    pc_parameters.SwapEffect = D3DSWAPEFFECT_COPY; // Keeps the picture for screenshots
    pc_parameters.hDeviceWindow = OpenDashboardWindow(parameters->BackBufferWidth, parameters->BackBufferHeight);
    pc_parameters.Windowed = TRUE;
    pc_parameters.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    const DWORD pc_flags = flags | D3DCREATE_FPU_PRESERVE;
    const HRESULT result = m_direct3d->CreateDeviceEx(adapter, type, pc_parameters.hDeviceWindow, pc_flags, &pc_parameters, NULL, &g_Device);
    if (SUCCEEDED(result))
    {
        *device = new IDirect3DDevice8(g_Device);
    }
    return result;
}

IDirect3DDevice8::IDirect3DDevice8(IDirect3DDevice9Ex *device) : m_device(device), m_texture(NULL), m_vertex_format(0), m_first_vertex(0)
{
    m_device->BeginScene();
}

void IDirect3DDevice8::Release()
{
    m_device->Release();
    g_Device = NULL;
    delete this;
}

// The Xbox ignores a depth buffer that isn't there, Direct3D 9 does nothing at all then
HRESULT IDirect3DDevice8::Clear(DWORD count, const D3DRECT *areas, DWORD flags, D3DCOLOR color, float z, DWORD stencil)
{
    IDirect3DSurface9 *depth = NULL;
    if (FAILED(m_device->GetDepthStencilSurface(&depth)))
    {
        return m_device->Clear(count, areas, flags & ~D3DCLEAR_ZBUFFER, color, z, stencil);
    }
    depth->Release();
    return m_device->Clear(count, areas, flags, color, z, stencil);
}

HRESULT IDirect3DDevice8::Present(const RECT *source, const RECT *target, HWND window, const RGNDATA *dirty)
{
    m_device->EndScene();
    const HRESULT result = m_device->PresentEx(source, target, window, dirty, 0);
    m_device->BeginScene();
    // Nothing waits for the screen while the window can't be seen
    if (result != D3D_OK)
    {
        Sleep(HIDDEN_FRAME_MS);
    }
    HandleWindowMessages();
    return result;
}

HRESULT IDirect3DDevice8::GetBackBuffer(INT, D3DBACKBUFFER_TYPE type, IDirect3DSurface8 **surface)
{
    IDirect3DSurface9 *pc_surface = NULL;
    const HRESULT result = m_device->GetBackBuffer(0, 0, type, &pc_surface);
    *surface = SUCCEEDED(result) ? new IDirect3DSurface8(pc_surface) : NULL;
    return result;
}

HRESULT IDirect3DDevice8::GetRenderTarget(IDirect3DSurface8 **surface)
{
    IDirect3DSurface9 *pc_surface = NULL;
    const HRESULT result = m_device->GetRenderTarget(0, &pc_surface);
    *surface = SUCCEEDED(result) ? new IDirect3DSurface8(pc_surface) : NULL;
    return result;
}

HRESULT IDirect3DDevice8::SetRenderTarget(IDirect3DSurface8 *target, IDirect3DSurface8 *depth)
{
    m_device->SetRenderTarget(0, target->Windows());
    return m_device->SetDepthStencilSurface(depth != NULL ? depth->Windows() : NULL);
}

IDirect3DTexture9 *CreatePcTexture(UINT width, UINT height, D3DFORMAT format)
{
    IDirect3DTexture9 *texture = NULL;
    const HRESULT result = g_Device->CreateTexture(width, height, 1, D3DUSAGE_DYNAMIC, format, D3DPOOL_DEFAULT, &texture, NULL);
    return SUCCEEDED(result) ? texture : NULL;
}

HRESULT IDirect3DDevice8::CreateTexture(UINT width, UINT height, UINT, DWORD, D3DFORMAT format, DWORD, IDirect3DTexture8 **texture)
{
    IDirect3DTexture9 *const pc_texture = CreatePcTexture(width, height, format);
    if (pc_texture == NULL)
    {
        return E_FAIL;
    }
    *texture = new IDirect3DTexture8();
    (*texture)->windows_texture = pc_texture;
    (*texture)->width = width;
    (*texture)->height = height;
    return D3D_OK;
}

HRESULT IDirect3DDevice8::CreateDepthStencilSurface(UINT width, UINT height, D3DFORMAT format, D3DMULTISAMPLE_TYPE samples, IDirect3DSurface8 **surface)
{
    IDirect3DSurface9 *pc_surface = NULL;
    const HRESULT result = m_device->CreateDepthStencilSurface(width, height, format, samples, 0, FALSE, &pc_surface, NULL);
    *surface = SUCCEEDED(result) ? new IDirect3DSurface8(pc_surface) : NULL;
    return result;
}

HRESULT IDirect3DDevice8::CreateVertexBuffer(UINT size, DWORD, DWORD, DWORD, IDirect3DVertexBuffer8 **buffer)
{
    IDirect3DVertexBuffer9 *pc_buffer = NULL;
    const HRESULT result = m_device->CreateVertexBuffer(size, D3DUSAGE_WRITEONLY, 0, D3DPOOL_DEFAULT, &pc_buffer, NULL);
    *buffer = SUCCEEDED(result) ? new IDirect3DVertexBuffer8(pc_buffer) : NULL;
    return result;
}

HRESULT IDirect3DDevice8::CreateIndexBuffer(UINT size, DWORD, D3DFORMAT format, DWORD, IDirect3DIndexBuffer8 **buffer)
{
    IDirect3DIndexBuffer9 *pc_buffer = NULL;
    const HRESULT result = m_device->CreateIndexBuffer(size, D3DUSAGE_WRITEONLY, format, D3DPOOL_DEFAULT, &pc_buffer, NULL);
    *buffer = SUCCEEDED(result) ? new IDirect3DIndexBuffer8(pc_buffer) : NULL;
    return result;
}

HRESULT IDirect3DDevice8::SetRenderState(D3DRENDERSTATETYPE state, DWORD value)
{
    return (state >= D3DRS_FIRST_XBOX_ONLY) ? D3D_OK : m_device->SetRenderState(state, value);
}

HRESULT IDirect3DDevice8::SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE state, DWORD value)
{
    const DWORD number = (DWORD)state;
    return (number >= FIRST_SAMPLER_STATE) ? m_device->SetSamplerState(stage, (D3DSAMPLERSTATETYPE)(number - FIRST_SAMPLER_STATE), value)
                                           : m_device->SetTextureStageState(stage, state, value);
}

HRESULT IDirect3DDevice8::SetTexture(DWORD stage, IDirect3DTexture8 *texture)
{
    m_texture = texture;
    return m_device->SetTexture(stage, texture != NULL ? texture->windows_texture : NULL);
}

HRESULT IDirect3DDevice8::SetVertexShader(DWORD format)
{
    m_vertex_format = format;
    return m_device->SetFVF(format);
}

HRESULT IDirect3DDevice8::SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX *matrix)
{
    return m_device->SetTransform(state, matrix);
}

HRESULT IDirect3DDevice8::SetLight(DWORD index, const D3DLIGHT8 *light)
{
    return m_device->SetLight(index, light);
}

HRESULT IDirect3DDevice8::LightEnable(DWORD index, BOOL is_on)
{
    return m_device->LightEnable(index, is_on);
}

HRESULT IDirect3DDevice8::SetMaterial(const D3DMATERIAL8 *material)
{
    return m_device->SetMaterial(material);
}

HRESULT IDirect3DDevice8::SetStreamSource(UINT stream, IDirect3DVertexBuffer8 *buffer, UINT stride)
{
    return m_device->SetStreamSource(stream, buffer != NULL ? buffer->Windows() : NULL, 0, stride);
}

HRESULT IDirect3DDevice8::SetIndices(IDirect3DIndexBuffer8 *buffer, UINT first_vertex)
{
    m_first_vertex = first_vertex;
    return m_device->SetIndices(buffer != NULL ? buffer->Windows() : NULL);
}

const void *IDirect3DDevice8::InTextureSizes(const void *vertices, UINT vertex_count, UINT stride)
{
    const BYTE *const bytes = (const BYTE *)vertices;
    m_scaled_vertices.assign(bytes, bytes + vertex_count * stride);
    for (UINT i = 0; i < vertex_count; i++)
    {
        float *const place = (float *)&m_scaled_vertices[(i + 1) * stride - TEXTURE_PLACE_SIZE];
        place[0] /= m_texture->width;
        place[1] /= m_texture->height;
    }
    return &m_scaled_vertices[0];
}

static UINT vertex_count_of(D3DPRIMITIVETYPE type, UINT count)
{
    switch (type)
    {
    case D3DPT_TRIANGLELIST:
        return count * 3;
    case D3DPT_LINELIST:
        return count * 2;
    default:
        return count + 2;
    }
}

HRESULT IDirect3DDevice8::DrawPrimitiveUP(D3DPRIMITIVETYPE type, UINT count, const void *vertices, UINT stride)
{
    const bool is_in_pixels = m_texture != NULL && m_texture->is_addressed_in_pixels && (m_vertex_format & D3DFVF_TEX1) != 0;
    return m_device->DrawPrimitiveUP(type, count, is_in_pixels ? InTextureSizes(vertices, vertex_count_of(type, count), stride) : vertices, stride);
}

HRESULT IDirect3DDevice8::DrawIndexedPrimitive(D3DPRIMITIVETYPE type, UINT lowest_index, UINT vertex_count, UINT first_index, UINT count)
{
    return m_device->DrawIndexedPrimitive(type, m_first_vertex, lowest_index, vertex_count, first_index, count);
}
