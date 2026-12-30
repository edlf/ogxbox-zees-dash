#ifndef SAVER_SCENES_H_
#define SAVER_SCENES_H_

#include "image.h"
#include "layout.h"
#include "ui.h"
#include "video.h"
#include <string>
#include <vector>

// What the screen saver shows
class SaverScene
{
  public:
    virtual ~SaverScene()
    {
    }
    // The whole screen, inside BeginFrame()/EndFrame()
    virtual void Draw() = 0;
    // False if there is nothing to show
    virtual bool IsUsable() const
    {
        return true;
    }
};

// Text that moves over the dimmed background, the time if it's empty
class TextScene : public SaverScene
{
  public:
    TextScene(Renderer &ui, const Layout &layout, const std::string &text);
    void Draw();

  private:
    Renderer &m_ui;
    const Layout &m_layout;
    std::wstring m_text;
    const DWORD m_start_tick;
};

// Over and over
class VideoScene : public SaverScene
{
  public:
    VideoScene(Renderer &ui, const Layout &layout, const VideoRequest &request);
    void Draw();
    bool IsUsable() const
    {
        return m_opened;
    }

  private:
    Renderer &m_ui;
    const Layout &m_layout;
    Video m_video;
    bool m_opened;
};

// A folder's pictures and those in its folders, in any order. Each fades in and out.
class SlideshowScene : public SaverScene
{
  public:
    SlideshowScene(Renderer &ui, const Layout &layout, const std::string &folder);
    void Draw();
    bool IsUsable() const
    {
        return !m_image.IsEmpty();
    }

  private:
    // The next that can be shown
    void LoadNext();
    bool Load(const std::string &path);
    void DrawPicture();

    Renderer &m_ui;
    const Layout &m_layout;
    std::vector<std::string> m_paths;
    size_t m_next;
    Image m_image;
    DWORD m_shown_tick;
};

#endif // SAVER_SCENES_H_
