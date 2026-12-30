#ifndef SCREEN_FRAME_H_
#define SCREEN_FRAME_H_

#include "dialog_presenter.h"
#include "layout.h"
#include "ui.h"
#include <string>

// What every full screen has: the background, a title line with the clock, a hint line
void DrawScreenFrame(Renderer &ui, const Layout &layout, const std::string &title, LPCWSTR hint);
// The line under the panels. Like the hint, it is small if it wouldn't fit otherwise.
void DrawScreenStatus(Renderer &ui, const Layout &layout, const std::string &status, Color color = COLOR_WHITE);
void DrawScreenHint(Renderer &ui, const Layout &layout, LPCWSTR hint);
// See-through, so the background shows. Its title is cut to fit.
void DrawScreenPanel(Renderer &ui, const Layout &layout, const PanelRect &box, const std::wstring &title, Color title_color);

// Dark ones behind the title line and the hint line, over a picture
void DrawCaptionBands(Renderer &ui, const Layout &layout);

#endif // SCREEN_FRAME_H_
