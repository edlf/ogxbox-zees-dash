#include "screen_map.h"
#include <math.h>

const ScreenPlacement FULL_SCREEN = {0, 0, SCREEN_SIZE_FULL, SCREEN_SIZE_FULL};

bool operator==(const ScreenPlacement &a, const ScreenPlacement &b)
{
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

static int clamp(int value, int lowest, int highest)
{
    return (value < lowest) ? lowest : (value > highest) ? highest : value;
}

ScreenPlacement ClampPlacement(const ScreenPlacement &placement)
{
    const ScreenPlacement clamped = {clamp(placement.x, -SCREEN_OFFSET_MAX, SCREEN_OFFSET_MAX),
                                     clamp(placement.y, -SCREEN_OFFSET_MAX, SCREEN_OFFSET_MAX),
                                     clamp(placement.width, SCREEN_SIZE_MIN, SCREEN_SIZE_FULL),
                                     clamp(placement.height, SCREEN_SIZE_MIN, SCREEN_SIZE_FULL)};
    return clamped;
}

ScreenMap::ScreenMap() : m_is_full_size(true), m_scale_x(1.0f), m_scale_y(1.0f), m_left(0.0f), m_top(0.0f)
{
}

static float scale_of(int percent)
{
    return (float)percent / SCREEN_SIZE_FULL;
}

ScreenMap::ScreenMap(const ScreenPlacement &placement, int screen_width, int screen_height)
    : m_is_full_size(placement.width == SCREEN_SIZE_FULL && placement.height == SCREEN_SIZE_FULL), m_scale_x(scale_of(placement.width)),
      m_scale_y(scale_of(placement.height)), m_left(placement.x + screen_width * (1.0f - m_scale_x) / 2),
      m_top(placement.y + screen_height * (1.0f - m_scale_y) / 2)
{
}

bool ScreenMap::IsFullSize() const
{
    return m_is_full_size;
}

float ScreenMap::X(float x) const
{
    return x * m_scale_x + m_left;
}

float ScreenMap::Y(float y) const
{
    return y * m_scale_y + m_top;
}

float ScreenMap::Edge(float position) const
{
    return m_is_full_size ? position : floorf(position + 0.5f);
}

float ScreenMap::EdgeX(float x) const
{
    return Edge(X(x));
}

float ScreenMap::EdgeY(float y) const
{
    return Edge(Y(y));
}
