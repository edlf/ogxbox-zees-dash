#ifndef XFONT_H_
#define XFONT_H_

#include <xtl.h>

#define XFONT_LEFT 0
#define XFONT_RIGHT 2
#define XFONT_CENTER 6
#define XFONT_TOP 0

#define XFONT_TRANSPARENT 1
#define XFONT_OPAQUE 2

// The XDK's bitmap fonts, for drawing to memory: white, to the right of x and below y
struct XFONT
{
  public:
    explicit XFONT(const BYTE *file) : m_file(file)
    {
    }
    void Release()
    {
        delete this;
    }
    void GetFontMetrics(unsigned *cell_height, unsigned *descent) const;
    // count is -1 for the whole text
    HRESULT GetTextExtent(LPCWSTR text, unsigned count, unsigned *width) const;
    HRESULT TextOutToMemory(void *pixels, unsigned pitch, unsigned width, unsigned height, D3DFORMAT format, LPCWSTR text, unsigned count, int x, int y) const;
    // The dashboard only does without its own texture of the characters if there is no memory for it
    HRESULT TextOut(IDirect3DSurface8 *, LPCWSTR, unsigned, long, long) const
    {
        return E_NOTIMPL;
    }
    void SetTextColor(D3DCOLOR) const
    {
    }
    void SetBkColor(D3DCOLOR) const
    {
    }
    void SetBkMode(int) const
    {
    }
    void SetTextAlignment(int) const
    {
    }

  private:
    struct Glyph;
    const Glyph &GlyphOf(wchar_t character) const;

    const BYTE *m_file;
};

// file must stay
HRESULT XFONT_OpenBitmapFontFromMemory(const void *file, unsigned size, XFONT **font);

#endif // XFONT_H_
