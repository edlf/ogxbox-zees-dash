#ifndef LINE_VIEW_H_
#define LINE_VIEW_H_

#include "ui.h"
#include <string>

// Lines of text being edited, scrolled sideways so the cursor can be seen
class LineView
{
  public:
    explicit LineView(Renderer &ui);
    void Reset();

    // Once a frame, for the line with the cursor
    void Follow(const std::string &line, size_t cursor, int width);
    void DrawLine(const std::string &line, const POINT &place, int width) const;
    // Blinks
    void DrawCursor(const std::string &line, size_t cursor, const POINT &place) const;

  private:
    int WidthBefore(const std::string &line, size_t column) const;

    Renderer &m_ui;
    size_t m_first_column;
};

#endif // LINE_VIEW_H_
