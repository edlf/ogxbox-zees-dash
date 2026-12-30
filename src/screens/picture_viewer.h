#ifndef PICTURE_VIEWER_H_
#define PICTURE_VIEWER_H_

#include "dialog_presenter.h"
#include "frame_clock.h"
#include "image.h"
#include "screen.h"
#include <string>
#include <vector>

// Pictures on the whole screen, one after the other
class PictureViewer : public Screen
{
  public:
    explicit PictureViewer(const ScreenTools &tools);
    void Configure(const Layout *layout);

    static bool CanShow(const std::string &path);

    // Starts with the one at index. Returns the last one shown.
    size_t Run(const std::vector<std::string> &paths, size_t index);
    void Draw();

  private:
    void Load();
    // False, with the reason, if it can't be shown
    bool LoadFile(const std::string &path);
    void ShowNext(int step);
    // The next one in an .xpr
    bool HasPart(int step) const;
    std::string DescribePosition() const;
    void HandleButtons();
    void Pan(int digital_buttons);
    void DrawPicture();
    void DrawCaption();

    Renderer &m_ui;
    GamepadInput &m_input;
    const Layout *m_layout;
    std::vector<std::string> m_paths;
    size_t m_index;
    int m_part; // Of an .xpr with several
    int m_part_count;
    Image m_image;
    std::string m_problem; // Instead of the picture
    int m_zoom;
    FLOAT m_center_x; // Of what is shown, 0 to 1 across the picture
    FLOAT m_center_y;
    FrameClock m_clock;
    bool m_caption;
    bool m_slideshow;
    DWORD m_shown_tick;
    bool m_open;
};

#endif // PICTURE_VIEWER_H_
