#ifndef IMAGE_H_
#define IMAGE_H_

#include <xtl.h>
#include "picture_size.h"
#include <string>
#include <vector>

// From 0 to 1 across the image
struct ImagePart
{
    FLOAT left;
    FLOAT top;
    FLOAT right;
    FLOAT bottom;
};
const ImagePart WHOLE_IMAGE = {0.0f, 0.0f, 1.0f, 1.0f};

// A picture for Renderer::DrawImage(): an Xbox packed resource (.xbx, .xpr,
// an xbe's title image) or a .png, .jpg, .bmp or .dds file
class Image
{
  public:
    Image();
    ~Image();

    // These are false, and it's empty, if it isn't a picture that can be shown

    // The one at index of those in the file
    bool LoadPacked(const std::vector<unsigned char> &data, size_t index);
    bool LoadFile(LPDIRECT3DDEVICE8 device, const std::string &path);
    // A whole file, .tga too, as detailed as fits in 1024 x 1024
    bool LoadPicture(LPDIRECT3DDEVICE8 device, const std::vector<unsigned char> &data);
    void Clear();

    bool IsEmpty() const
    {
        return m_texture == NULL;
    }
    // After LoadPacked() and LoadPicture(): the texture can have other proportions
    const PictureSize &Size() const
    {
        return m_size;
    }
    // part as the texture's own coordinates
    ImagePart TexturePart(const ImagePart &part) const;
    LPDIRECT3DTEXTURE8 Texture() const
    {
        return m_texture;
    }

  private:
    Image(const Image &);
    Image &operator=(const Image &);

    LPDIRECT3DTEXTURE8 m_texture; // m_packed, or D3DX's own
    D3DTexture m_packed;
    bool m_is_linear;
    PictureSize m_size;
    void *m_pixels; // m_packed's, in memory the GPU reads
};

#endif // IMAGE_H_
