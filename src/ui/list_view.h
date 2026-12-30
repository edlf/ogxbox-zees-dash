#ifndef LIST_VIEW_H_
#define LIST_VIEW_H_

#include "gamepad_input.h"
#include "ui.h"

// Where a list's rows go, in screen pixels
struct ListArea
{
    int left; // Of the selection bar
    int right;
    int top;
    int row_height; // Pitch
    int bar_height; // Of a row's selection bar
    int visible;    // Rows shown at once
    int scroll_width; // Of the scroll bar, at the right end if there is more than fits
};

// The selection of a scrolling list and its sliding bar. Rows are drawn by
// the owner: Prepare() once a frame, then the rows from FirstVisible().
class ListView
{
  public:
    ListView();

    void Reset(int count, int selected);
    int Count() const
    {
        return m_count;
    }
    int Selected() const
    {
        return m_selected;
    }
    int FirstVisible() const
    {
        return m_first_visible;
    }
    // One past the last row shown
    int EndVisible(const ListArea &area) const;
    static int RowTop(const ListArea &area, int slot)
    {
        return area.top + slot * area.row_height;
    }

    // The D-pad, once a frame with what is held: up and down move and wrap
    // around, left and right move a page. A keyboard's Home, End, Page Up and
    // Page Down too. True if the selection moved.
    bool HandleDirections(int digital_buttons, const ListArea &area);
    void MoveBy(int rows);

    void Prepare(const ListArea &area);
    // Leaves a gap before the scroll bar
    void DrawBar(Renderer &ui, const ListArea &area, D3DCOLOR color) const;
    // Along the right edge of the area, if there is more than fits
    void DrawScrollBar(Renderer &ui, const ListArea &area) const;

  private:
    int m_count;
    int m_selected;
    int m_first_visible;
    bool m_placed; // The bar is on a row, so it slides to the next
    FLOAT m_bar_y;
    DWORD m_bar_tick;
    DpadRepeat m_vertical;
    DpadRepeat m_page;
};

#endif // LIST_VIEW_H_
