#ifndef TEXT_FIT_H_
#define TEXT_FIT_H_

#include "ui.h"
#include <string>
#include <vector>

// Cut with "..." at the end if it's wider than width
std::wstring FitText(const Renderer &ui, Font font, const std::wstring &text, int width);
// Cut with "..." at the start, so a path keeps its end
std::wstring FitPath(const Renderer &ui, Font font, const std::wstring &text, int width);
// Broken at spaces (and in words that are too long) and at \n
std::vector<std::wstring> WrapText(const Renderer &ui, Font font, const std::wstring &text, int width);

#endif // TEXT_FIT_H_
