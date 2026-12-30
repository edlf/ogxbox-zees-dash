#ifndef LIST_PANELS_H_
#define LIST_PANELS_H_

#include "dialog_presenter.h"
#include "image.h"
#include "layout.h"
#include "list_view.h"
#include "ui.h"
#include <string>

// The home screen's and the saved games' two panels: a list on the left, what
// is selected in it on the right
PanelRect ListPanelBox(const Layout &layout);
PanelRect DetailPanelBox(const Layout &layout);
// The list's rows
ListArea ListPanelArea(const Renderer &ui, const Layout &layout);
int DetailPanelTop(const Layout &layout);

// slot counts from the first visible row. mark is at the right end, or empty.
void DrawListRow(Renderer &ui, const Layout &layout, int slot, const std::string &text, const wchar_t *mark, Color color);
void DrawEmptyList(Renderer &ui, const Layout &layout);
// Returns where the text under it starts
int DrawDetailPicture(Renderer &ui, const Layout &layout, const Image &picture);
// Cut at the end if it's too long
void DrawDetailText(Renderer &ui, const Layout &layout, const std::string &text, int top, Color color);
// Cut at the start if it's too long, so a path keeps its end
void DrawDetailLine(Renderer &ui, const Layout &layout, const std::string &text, int top, Color color);

#endif // LIST_PANELS_H_
