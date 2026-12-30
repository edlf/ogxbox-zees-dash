#ifndef PANE_VIEW_H_
#define PANE_VIEW_H_

#include "dialog_presenter.h"
#include "entry_pane.h"
#include "layout.h"
#include "ui.h"

// How panes of files look and where they are
class PaneView
{
  public:
    PaneView(Renderer &ui, const Layout &layout) : m_ui(ui), m_layout(layout)
    {
    }
    // Side by side, the left one is 0
    PanelRect HalfBox(int pane) const;
    PanelRect WholeBox() const;
    ListArea Rows(const PanelRect &box) const;

    // The buttons work in the active one. A whole one has dates.
    void DrawHalf(const EntryPane &pane, int index, bool active) const;
    void DrawWhole(const EntryPane &pane) const;
    // "3 of 20 marked, files 1.2 MB"
    static std::string DescribeEntries(const EntryPane &pane);

  private:
    PaneView(const PaneView &);
    PaneView &operator=(const PaneView &);

    struct PaneRow
    {
        int entry;
        bool is_selected;
        bool has_date;
    };

    void Draw(const EntryPane &pane, const PanelRect &box, bool active) const;
    void DrawRow(const EntryPane &pane, const PaneRow &row, const ListArea &area) const;
    int DateWidth() const;

    Renderer &m_ui;
    const Layout &m_layout;
};

#endif // PANE_VIEW_H_
