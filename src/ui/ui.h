#ifndef UI_H_
#define UI_H_

#include <xtl.h>
#include <xfont.h>

#include "dash_config.h"
#include "image.h"
#include "layout.h"
#include "theme.h"

class ModelPicture;
struct ModelView;
class Video;

// Called once a frame, after it is shown, whatever screen is open
class FrameObserver
{
  public:
    virtual ~FrameObserver()
    {
    }
    virtual void OnFrameShown() = 0;
};

// Drawing is in screen pixels; positions come from a Layout per mode

enum VideoMode
{
    VIDEO_MODE_480I = 0,
    VIDEO_MODE_480P = 1,
    VIDEO_MODE_720P = 2
};

enum Font
{
    FONT_TEXT = 0, // Proportional, everything except the table
    FONT_TABLE,    // Monospace, partition table values
    FONT_TITLE,    // Large bold, warning titles
    FONT_SMALL,    // FONT_TEXT as it is without large text
    FONT_COUNT
};

// Characters the GPU text has glyphs for, Latin-1's; others draw as '?'
static const int FONT_FIRST_CHAR = 32;
static const int FONT_LAST_CHAR = 255;
static const int FONT_GLYPH_COUNT = FONT_LAST_CHAR - FONT_FIRST_CHAR + 1;

// A font's characters drawn once with XFONT into a texture (white, coverage
// in alpha), slots of advance plus pad; text is tinted quads
struct FontAtlas
{
    LPDIRECT3DTEXTURE8 texture; // NULL: this font is drawn with XFONT
    int width;                  // Texture size, powers of two
    int height;
    int cell;                   // Slot height: the font's character cell
    int above;                  // How much of it is over the text's top, for accents
    int pad;
    short u[FONT_GLYPH_COUNT];  // Left and top of each character's slot
    short v[FONT_GLYPH_COUNT];
    short advance[FONT_GLYPH_COUNT];
};


// On screen, in layout pixels
struct ImageTarget
{
    FLOAT left;
    FLOAT top;
    FLOAT right;
    FLOAT bottom;
};

class Renderer
{
  public:
    Renderer();
    ~Renderer();

    // What the cable and the console's settings allow
    static VideoMode BestVideoMode();
    void Init(VideoMode mode);
    // Safe to call more than once
    void Shutdown();

    LPCWSTR GetVideoModeName() const;

    void BeginFrame();
    void EndFrame();
    // NULL for none
    void SetFrameObserver(FrameObserver *observer)
    {
        m_frame_observer = observer;
    }

    // For loading images
    LPDIRECT3DDEVICE8 Device() const
    {
        return m_device;
    }
    // In layout pixels, a part of it stretched to the rectangle. Draws nothing if it is empty.
    void DrawImage(const Image &image, FLOAT x1, FLOAT y1, FLOAT x2, FLOAT y2, const ImagePart &part = WHOLE_IMAGE);
    // On the whole screen
    void DrawModel(const ModelPicture &model, const ModelView &view);
    // Its picture stretched to the rectangle, in layout pixels. It has to have one.
    void DrawVideo(const Video &video, FLOAT x1, FLOAT y1, FLOAT x2, FLOAT y2);
    // What is on screen, as a .bmp. False if it can't be written.
    bool SaveScreenshot(const char *path) const;

    void SetPicture(const PictureSettings &picture);
    void SetTextSize(TextSize size);
    // For the video mode and the text size
    const Layout &ScreenLayout() const;

    // SetTheme() applies from the next draw; out of range indexes are ignored
    static int GetThemeCount();
    static const Theme &GetThemeAt(int index);
    // Case insensitive, -1 if there is none
    static int FindTheme(const char *name);
    void SetTheme(int index);
    int GetThemeIndex() const
    {
        return m_theme_index;
    }
    const Theme &GetTheme() const
    {
        return GetThemeAt(m_theme_index);
    }


    // For all that is drawn after, but the background, FillScreen() and DrawModel()
    void SetPlacement(const ScreenPlacement &placement);

    // In layout pixels. Drawn by the GPU from a font texture (BuildFontAtlas),
    // laid out like XFONT; with XFONT itself if there is no texture.
    void Text(Font font, LPCWSTR text, int x, int y, Color color, int align = XFONT_LEFT);
    int TextWidth(Font font, LPCWSTR text) const;
    // The character cell (what XFONT_TOP aligns to)
    int FontHeight(Font font) const;
    // Part of the cell below the baseline (tails of p, g, y)
    int FontDescent(Font font) const;
    int FontCapHeight(Font font) const;
    // Top y so text looks centered: the capitals are centered, descenders hang
    // below and the accent room above is left out
    int TextYCentered(Font font, int top, int bottom) const
    {
        const int cap_height = FontCapHeight(font);
        const int above_caps = FontHeight(font) - FontDescent(font) - cap_height; // Accent room in the cell
        return top + (bottom - top - cap_height) / 2 - above_caps;
    }
    // Font height plus padding above and below, plus a pixel if needed so the
    // space around the capitals is even. Use with TextYCentered().
    int TextBoxHeight(Font font, int padding) const
    {
        int height = FontHeight(font) + 2 * padding;
        if ((height - FontCapHeight(font)) % 2 != 0)
        {
            height++;
        }
        return height;
    }
    // Vertical gradient, in layout pixels
    void Rect(FLOAT x1, FLOAT y1, FLOAT x2, FLOAT y2, D3DCOLOR top_color, D3DCOLOR bottom_color);
    // 1 pixel outline just inside the rectangle (x2/y2 exclusive, like Rect)
    void Outline(FLOAT x1, FLOAT y1, FLOAT x2, FLOAT y2, D3DCOLOR color);
    // Fills the whole back buffer, side bars included. Used with an alpha for fades.
    void FillScreen(D3DCOLOR color);
    // Over the whole back buffer; call it first in a frame. Its own clock: a
    // long gap counts as a short step.
    void DrawBackground();

  private:
    bool CreateDevice(VideoMode mode);
    void ShowBlack();
    void LoadFonts();
    void ReleaseFonts();

    bool BuildFontAtlas(int font);
    // The atlas's pixels into its texture; false (and no texture) if refused
    bool UploadAtlas(FontAtlas &atlas, const DWORD *pixels);
    // part is in the texture's own coordinates
    void DrawTexture(LPDIRECT3DTEXTURE8 texture, const ImageTarget &target, const ImagePart &part);
    // XFONT on the back buffer, for a font without a texture
    void TextXFont(Font font, LPCWSTR text, long screen_x, long screen_y, Color color, int align);
    // Quads for each character, in the batch's font, from pen (layout pixels)
    void BatchText(LPCWSTR text, POINT pen, D3DCOLOR color);
    // Per font batches, flushed when the font changes, before other drawing,
    // and at the end of the frame
    void FlushText();

    // DrawBackground's steps: the gradient texture for the theme, the
    // background's clock, and how the texture is sampled (exact texels)
    void RebuildBackgroundGradient();
    void AdvanceBackgroundClock();
    void SetBackgroundTextureStages();
    // Rectangle in screen pixels
    void ScreenRect(FLOAT x1, FLOAT y1, FLOAT x2, FLOAT y2, D3DCOLOR top_color, D3DCOLOR bottom_color);

    LPDIRECT3D8 m_d3d;
    TextSize m_text_size;
    FrameObserver *m_frame_observer;
    LPDIRECT3DDEVICE8 m_device;
    XFONT *m_fonts[FONT_COUNT];
    FontAtlas m_atlases[FONT_COUNT];
    int m_text_batch_font;  // Font of the text waiting in the batch (see FlushText)
    int m_text_batch_count;
    int m_font_heights[FONT_COUNT];  // Read once when the fonts are loaded
    int m_font_descents[FONT_COUNT]; // Below the baseline, part of the cell height
    int m_font_cap_heights[FONT_COUNT];

    ScreenMap m_map;
    int m_theme_index;
    // The background's gradient (see background.h), for the theme it was made for
    LPDIRECT3DTEXTURE8 m_background_texture;
    int m_background_texture_theme;
    double m_background_seconds; // Background clock, see DrawBackground()
    DWORD m_background_tick;     // When it was last drawn, 0 before the first time
    VideoMode m_video_mode;
    unsigned int m_width;
    unsigned int m_height;
};

#endif // UI_H_
