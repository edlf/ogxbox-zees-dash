#include <xfont.h>

// The file format is in the XDK's xfontformat.h: a header, where each glyph
// is, runs of segments (16 characters each), the segments, and the glyphs

static const WORD FONT_SIGNATURE = 'T' | ('N' << 8);
static const int SEGMENT_CHARACTERS = 16;

#pragma pack(push, 1)
struct FontHeader
{
    WORD signature;
    WORD version;
    WORD glyph_count;
    WORD run_count;
    WORD default_character;
    BYTE cell_height;
    BYTE descent;
    BYTE level_bits; // Of a pixel that is partly covered
    BYTE run_bits;   // Of a number of pixels
    BYTE largest_height;
    BYTE largest_width;
};

struct SegmentRun
{
    WORD first_segment;
    WORD segment_count;
    WORD first_descriptor;
};

struct SegmentDescriptor
{
    WORD first_glyph;
    WORD characters; // A bit for each it has
};

struct XFONT::Glyph
{
    BYTE height;
    BYTE width;
    BYTE advance;
    signed char left;
    signed char above_baseline;
    BYTE bitmap[1]; // As long as it takes
};
#pragma pack(pop)

// The lowest bits first
class BitReader
{
  public:
    explicit BitReader(const BYTE *bytes) : m_bytes(bytes), m_position(0)
    {
    }
    unsigned Read(int count)
    {
        unsigned value = 0;
        for (int i = 0; i < count; i++, m_position++)
        {
            value |= ((m_bytes[m_position / 8] >> (m_position % 8)) & 1u) << i;
        }
        return value;
    }

  private:
    const BYTE *m_bytes;
    size_t m_position;
};

// Runs of empty and full pixels in turn, with single ones in between that are
// partly covered
class GlyphPixels
{
  public:
    GlyphPixels(const BYTE *bitmap, const FontHeader &header) : m_bits(bitmap), m_header(header), m_left(0), m_is_full(true)
    {
    }
    // 0 to 255, for the next pixel
    BYTE Next()
    {
        while (m_left == 0)
        {
            const unsigned count = m_bits.Read(m_header.run_bits);
            const unsigned level = (count == 0) ? m_bits.Read(m_header.level_bits) : 0;
            if (level != 0)
            {
                return (BYTE)(level * 255 >> m_header.level_bits);
            }
            m_is_full = !m_is_full;
            m_left = RunLength(count);
        }
        m_left--;
        return m_is_full ? 255 : 0;
    }

  private:
    // A number that is as large as it can be goes on
    unsigned RunLength(unsigned first)
    {
        const unsigned largest = (1u << m_header.run_bits) - 1;
        unsigned length = first;
        for (unsigned part = first; part == largest; length += part)
        {
            part = m_bits.Read(m_header.run_bits);
        }
        return length;
    }

    BitReader m_bits;
    const FontHeader &m_header;
    unsigned m_left;
    bool m_is_full;
};

static const FontHeader &header_of(const BYTE *file)
{
    return *(const FontHeader *)file;
}

static int count_bits(unsigned value)
{
    int count = 0;
    for (; value != 0; value &= value - 1)
    {
        count++;
    }
    return count;
}

// -1 if the font doesn't have it
static int glyph_index(const BYTE *file, wchar_t character)
{
    const FontHeader &header = header_of(file);
    const SegmentRun *const runs = (const SegmentRun *)(file + sizeof(FontHeader) + header.glyph_count * sizeof(DWORD));
    const SegmentDescriptor *const descriptors = (const SegmentDescriptor *)(runs + header.run_count);
    const int segment = character / SEGMENT_CHARACTERS;
    const unsigned bit = 1u << (character % SEGMENT_CHARACTERS);
    for (int i = 0; i < header.run_count; i++)
    {
        const int place = segment - runs[i].first_segment;
        if (place >= 0 && place < runs[i].segment_count)
        {
            const SegmentDescriptor &descriptor = descriptors[runs[i].first_descriptor + place];
            return (descriptor.characters & bit) ? descriptor.first_glyph + count_bits(descriptor.characters & (bit - 1)) : -1;
        }
    }
    return -1;
}

const XFONT::Glyph &XFONT::GlyphOf(wchar_t character) const
{
    const DWORD *const offsets = (const DWORD *)(m_file + sizeof(FontHeader));
    const int index = glyph_index(m_file, character);
    return *(const Glyph *)(m_file + offsets[index >= 0 ? index : glyph_index(m_file, header_of(m_file).default_character)]);
}

HRESULT XFONT_OpenBitmapFontFromMemory(const void *file, unsigned size, XFONT **font)
{
    const bool is_font = size > sizeof(FontHeader) && ((const FontHeader *)file)->signature == FONT_SIGNATURE;
    *font = is_font ? new XFONT((const BYTE *)file) : NULL;
    return is_font ? S_OK : E_FAIL;
}

void XFONT::GetFontMetrics(unsigned *cell_height, unsigned *descent) const
{
    *cell_height = header_of(m_file).cell_height;
    *descent = header_of(m_file).descent;
}

HRESULT XFONT::GetTextExtent(LPCWSTR text, unsigned count, unsigned *width) const
{
    *width = 0;
    for (unsigned i = 0; i < count && text[i] != L'\0'; i++)
    {
        *width += GlyphOf(text[i]).advance;
    }
    return S_OK;
}

HRESULT XFONT::TextOutToMemory(void *pixels, unsigned pitch, unsigned width, unsigned height, D3DFORMAT, LPCWSTR text, unsigned count, int x, int y) const
{
    const FontHeader &header = header_of(m_file);
    int pen = x;
    for (unsigned i = 0; i < count; i++)
    {
        const Glyph &glyph = GlyphOf(text[i]);
        const int left = pen + glyph.left;
        const int top = y + header.cell_height - header.descent - glyph.above_baseline;
        GlyphPixels coverage(glyph.bitmap, header);
        for (int place = 0; place < glyph.width * glyph.height; place++)
        {
            const BYTE level = coverage.Next();
            const int column = left + place % glyph.width;
            const int row = top + place / glyph.width;
            if (level != 0 && column >= 0 && row >= 0 && column < (int)width && row < (int)height)
            {
                ((DWORD *)((BYTE *)pixels + row * pitch))[column] = D3DCOLOR_XRGB(level, level, level);
            }
        }
        pen += glyph.advance;
    }
    return S_OK;
}
