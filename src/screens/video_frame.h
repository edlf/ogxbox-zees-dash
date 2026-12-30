#ifndef VIDEO_FRAME_H_
#define VIDEO_FRAME_H_

#include "dialog_presenter.h"
#include "layout.h"
#include "ui.h"
#include "video.h"

// As large as fits, in the middle across. Returns where it ends.
int DrawVideoAtTop(Renderer &ui, const Video &video, const PanelRect &box);
// The whole screen, black around the video
void DrawVideoFullScreen(Renderer &ui, const Video &video, const Layout &layout);

#endif // VIDEO_FRAME_H_
