#ifndef SCREEN_SAVER_H_
#define SCREEN_SAVER_H_

#include "dialog_presenter.h"
#include "music_queue.h"
#include "saver_scenes.h"
#include "saver_settings.h"

struct ScreenSaverParts
{
    ScreenTools tools;
    MusicQueue &music;
};

// The clock, a text, a video or pictures, until a button is pressed
class ScreenSaver
{
  public:
    explicit ScreenSaver(const ScreenSaverParts &parts);
    void Configure(const Layout *layout);
    // Percent, for videos
    void SetVolume(int percent)
    {
        m_volume = percent;
    }

    void Run(const SaverSettings &settings);
    bool IsShowing() const
    {
        return m_showing;
    }
    // Ends it, e.g. when a disc is inserted
    void Wake()
    {
        m_showing = false;
    }

  private:
    // Not NULL. The caller deletes it.
    SaverScene *MakeScene(const SaverSettings &settings) const;
    void ShowScene(SaverScene &scene);

    Renderer &m_ui;
    GamepadInput &m_input;
    MusicQueue &m_music;
    const Layout *m_layout;
    int m_volume;
    bool m_showing;
};

#endif // SCREEN_SAVER_H_
