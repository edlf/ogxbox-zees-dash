#include "image.h"
#include "packed_textures.h"
#include "path_utils.h"
#include <string.h>

static const UINT FILE_IMAGE_SIZE = 256;      // Files are scaled to this
static const UINT PICTURE_MAX_SIDE = 1024;
static const UINT PICTURE_MIN_SIDE = 8;
static const DWORD PACKED_FILE_MAX_SIZE = 512 * 1024;

Image::Image() : m_texture(NULL), m_is_linear(false), m_pixels(NULL)
{
    memset(&m_packed, 0, sizeof(m_packed));
    memset(&m_size, 0, sizeof(m_size));
}

Image::~Image()
{
    Clear();
}

void Image::Clear()
{
    if (m_pixels != NULL)
    {
        m_packed.BlockUntilNotBusy();
        XPhysicalFree(m_pixels);
        m_pixels = NULL;
    }
    else if (m_texture != NULL)
    {
        m_texture->Release();
    }
    m_texture = NULL;
    m_is_linear = false;
}

bool Image::LoadPacked(const std::vector<unsigned char> &data, size_t index)
{
    Clear();
    const std::vector<PackedTexture> textures = ListPackedTextures(data);
    if (index >= textures.size())
    {
        return false;
    }
    const PackedTexture &texture = textures[index];
    // The smaller levels follow, less than the largest in all
    const size_t left = data.size() - texture.offset;
    const size_t size = (left < 2 * texture.byte_count) ? left : 2 * texture.byte_count;
    m_pixels = XPhysicalAlloc(size, MAXULONG_PTR, D3DTEXTURE_ALIGNMENT, PAGE_READWRITE | PAGE_WRITECOMBINE);
    if (m_pixels == NULL)
    {
        return false;
    }
    memcpy(m_pixels, &data[texture.offset], size);
    memset(&m_packed, 0, sizeof(m_packed));
    m_packed.Common = texture.common;
    m_packed.Format = texture.format;
    m_packed.Size = texture.size;
    m_packed.Register(m_pixels);
    m_texture = &m_packed;
    m_is_linear = texture.is_linear;
    m_size.width = texture.width;
    m_size.height = texture.height;
    return true;
}

ImagePart Image::TexturePart(const ImagePart &part) const
{
    const FLOAT width = m_is_linear ? (FLOAT)m_size.width : 1.0f;
    const FLOAT height = m_is_linear ? (FLOAT)m_size.height : 1.0f;
    const ImagePart scaled = {part.left * width, part.top * height, part.right * width, part.bottom * height};
    return scaled;
}

// The power of two that holds size pixels
static UINT texture_side(UINT size)
{
    UINT side = PICTURE_MIN_SIDE;
    while (side < size && side < PICTURE_MAX_SIDE)
    {
        side *= 2;
    }
    return side;
}

bool Image::LoadPicture(LPDIRECT3DDEVICE8 device, const std::vector<unsigned char> &data)
{
    PictureSize size;
    Clear();
    if (data.empty() || !ReadPictureSize(&data[0], data.size(), size))
    {
        return LoadPacked(data, 0);
    }
    if (FAILED(D3DXCreateTextureFromFileInMemoryEx(device,
                                                   &data[0],
                                                   (UINT)data.size(),
                                                   texture_side(size.width),
                                                   texture_side(size.height),
                                                   1,
                                                   0,
                                                   D3DFMT_A8R8G8B8,
                                                   0,
                                                   D3DX_FILTER_TRIANGLE,
                                                   D3DX_FILTER_NONE,
                                                   0,
                                                   NULL,
                                                   NULL,
                                                   &m_texture)))
    {
        m_texture = NULL;
        return false;
    }
    m_size = size;
    return true;
}

static std::vector<unsigned char> read_packed_file(const std::string &path)
{
    std::vector<unsigned char> data;
    HANDLE file = CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
    {
        return data;
    }
    const DWORD size = GetFileSize(file, NULL);
    DWORD read = 0;
    if (size > 0 && size <= PACKED_FILE_MAX_SIZE)
    {
        data.resize(size);
        if (!ReadFile(file, &data[0], size, &read, NULL))
        {
            read = 0;
        }
        data.resize(read);
    }
    CloseHandle(file);
    return data;
}

bool Image::LoadFile(LPDIRECT3DDEVICE8 device, const std::string &path)
{
    Clear();
    const std::string extension = ExtensionOf(path);
    if (extension == "xbx" || extension == "xpr")
    {
        return LoadPacked(read_packed_file(path), 0);
    }
    if (FAILED(D3DXCreateTextureFromFileEx(
            device, path.c_str(), FILE_IMAGE_SIZE, FILE_IMAGE_SIZE, 1, 0, D3DFMT_A8R8G8B8, 0, D3DX_FILTER_LINEAR, D3DX_FILTER_NONE, 0, NULL, NULL, &m_texture)))
    {
        m_texture = NULL;
        return false;
    }
    return true;
}
