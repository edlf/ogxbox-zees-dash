#ifndef SCREEN_MAP_H_
#define SCREEN_MAP_H_

// No XDK headers.

// The furthest the picture can be moved, in screen pixels
const int SCREEN_OFFSET_MAX = 48;
// Of the screen, in percent
const int SCREEN_SIZE_MIN = 80;
const int SCREEN_SIZE_FULL = 100;

// Where the picture is on the TV. Everything but the background follows it.
struct ScreenPlacement
{
    int x;
    int y;
    int width;
    int height;
};

extern const ScreenPlacement FULL_SCREEN;

bool operator==(const ScreenPlacement &a, const ScreenPlacement &b);
// Within the limits
ScreenPlacement ClampPlacement(const ScreenPlacement &placement);

// From layout pixels to the screen's. The picture shrinks towards the middle.
class ScreenMap
{
  public:
    ScreenMap();
    ScreenMap(const ScreenPlacement &placement, int screen_width, int screen_height);

    // One layout pixel is one of the screen's
    bool IsFullSize() const;
    float X(float x) const;
    float Y(float y) const;
    // On whole pixels in a smaller picture, so that edges stay sharp
    float EdgeX(float x) const;
    float EdgeY(float y) const;

  private:
    float Edge(float position) const;

    bool m_is_full_size;
    float m_scale_x;
    float m_scale_y;
    float m_left;
    float m_top;
};

#endif // SCREEN_MAP_H_
