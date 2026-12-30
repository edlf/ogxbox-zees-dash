#ifndef MODEL_VIEWER_H_
#define MODEL_VIEWER_H_

#include "dialog_presenter.h"
#include "frame_clock.h"
#include "model_picture.h"
#include "screen.h"
#include <string>
#include <vector>

// 3D models on the whole screen, one after the other
class ModelViewer : public Screen
{
  public:
    explicit ModelViewer(const ScreenTools &tools);
    void Configure(const Layout *layout);

    static bool CanShow(const std::string &path);

    // Starts with the one at index. Returns the last one shown.
    size_t Run(const std::vector<std::string> &paths, size_t index);
    void Draw();

  private:
    void Load();
    // False, with the reason, if it can't be shown
    bool LoadFile(const std::string &path);
    void HandleButtons();
    void Turn(int digital_buttons);
    void DrawCaption();

    Renderer &m_ui;
    GamepadInput &m_input;
    const Layout *m_layout;
    std::vector<std::string> m_paths;
    size_t m_index;
    ModelPicture m_model;
    std::string m_problem; // Instead of the model
    size_t m_triangle_count;
    ModelView m_view;
    FrameClock m_clock;
    bool m_turns; // By itself, until it's turned by hand
    bool m_caption;
    bool m_open;
};

#endif // MODEL_VIEWER_H_
