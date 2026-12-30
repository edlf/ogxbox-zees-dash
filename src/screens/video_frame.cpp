#include "video_frame.h"
#include "picture_fit.h"

static FitSize size_on_screen(const Renderer &ui, const Video &video)
{
    const PictureSize picture = {(unsigned int)video.Width(), (unsigned int)video.Height()};
    return PictureOnScreen(ui.ScreenLayout(), picture);
}

int DrawVideoAtTop(Renderer &ui, const Video &video, const PanelRect &box)
{
    const FitSize room = {(FLOAT)(box.right - box.left), (FLOAT)(box.bottom - box.top)};
    const FitSize size = size_on_screen(ui, video);
    const FLOAT scale = ScaleToFit(size, room);
    const FLOAT left = box.left + (room.width - size.width * scale) / 2;
    const FLOAT bottom = box.top + size.height * scale;
    ui.DrawVideo(video, left, (FLOAT)box.top, left + size.width * scale, bottom);
    return (int)bottom;
}

void DrawVideoFullScreen(Renderer &ui, const Video &video, const Layout &layout)
{
    const FitSize screen = {(FLOAT)layout.width, (FLOAT)layout.height};
    const FitSize size = size_on_screen(ui, video);
    const FLOAT scale = ScaleToFit(size, screen);
    const FLOAT left = (screen.width - size.width * scale) / 2;
    const FLOAT top = (screen.height - size.height * scale) / 2;
    ui.FillScreen(D3DCOLOR_XRGB(0, 0, 0));
    ui.DrawVideo(video, left, top, screen.width - left, screen.height - top);
}
