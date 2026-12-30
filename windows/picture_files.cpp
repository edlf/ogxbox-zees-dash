#include <xtl.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <vector>

// D3DX's part that reads pictures, with what Windows can decode: .png, .jpg,
// .bmp and .dds, but no .tga

using Microsoft::WRL::ComPtr;

static bool decode_picture(const void *data, UINT size, UINT width, UINT height, DWORD *pixels)
{
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> converter;
    ComPtr<IWICBitmapScaler> scaler;
    const UINT pitch = width * sizeof(DWORD);
    return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
           SUCCEEDED(factory->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromMemory((BYTE *)const_cast<void *>(data), size)) &&
           SUCCEEDED(factory->CreateDecoderFromStream(stream.Get(), NULL, WICDecodeMetadataCacheOnDemand, &decoder)) &&
           SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateFormatConverter(&converter)) &&
           SUCCEEDED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom)) &&
           SUCCEEDED(factory->CreateBitmapScaler(&scaler)) && SUCCEEDED(scaler->Initialize(converter.Get(), width, height, WICBitmapInterpolationModeFant)) &&
           SUCCEEDED(scaler->CopyPixels(NULL, pitch, pitch * height, (BYTE *)pixels));
}

HRESULT D3DXCreateTextureFromFileInMemoryEx(IDirect3DDevice8 *device, const void *data, UINT size, UINT width, UINT height, UINT levels, DWORD usage,
                                            D3DFORMAT format, DWORD pool, DWORD, DWORD, D3DCOLOR, void *, PALETTEENTRY *, IDirect3DTexture8 **texture)
{
    std::vector<DWORD> pixels(width * height);
    D3DLOCKED_RECT locked;
    if (!decode_picture(data, size, width, height, &pixels[0]) || FAILED(device->CreateTexture(width, height, levels, usage, format, pool, texture)))
    {
        return E_FAIL;
    }
    (*texture)->LockRect(0, &locked, NULL, 0);
    memcpy(locked.pBits, &pixels[0], pixels.size() * sizeof(DWORD));
    return (*texture)->UnlockRect(0);
}

static std::vector<BYTE> read_file(LPCSTR path)
{
    std::vector<BYTE> data;
    HANDLE file = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
    {
        return data;
    }
    DWORD read = 0;
    data.resize(GetFileSize(file, NULL));
    if (!data.empty() && !ReadFile(file, &data[0], (DWORD)data.size(), &read, NULL))
    {
        read = 0;
    }
    data.resize(read);
    CloseHandle(file);
    return data;
}

HRESULT D3DXCreateTextureFromFileEx(IDirect3DDevice8 *device, LPCSTR path, UINT width, UINT height, UINT levels, DWORD usage, D3DFORMAT format, DWORD pool,
                                    DWORD filter, DWORD level_filter, D3DCOLOR color_key, void *info, PALETTEENTRY *palette, IDirect3DTexture8 **texture)
{
    const std::vector<BYTE> data = read_file(path);
    if (data.empty())
    {
        return E_FAIL;
    }
    return D3DXCreateTextureFromFileInMemoryEx(
        device, &data[0], (UINT)data.size(), width, height, levels, usage, format, pool, filter, level_filter, color_key, info, palette, texture);
}
