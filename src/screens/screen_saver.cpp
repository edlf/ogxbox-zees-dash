#include "screen_saver.h"

ScreenSaver::ScreenSaver(const ScreenSaverParts &parts)
    : m_ui(parts.tools.ui), m_input(parts.tools.input), m_music(parts.music), m_layout(&g_Layout480), m_volume(100), m_showing(false)
{
}

void ScreenSaver::Configure(const Layout *layout)
{
    m_layout = layout;
}

SaverScene *ScreenSaver::MakeScene(const SaverSettings &settings) const
{
    const bool has_sound = settings.keeps_music && !m_music.IsPlaying();
    const VideoRequest video = {settings.video, has_sound ? m_volume : 0, true};
    switch (UsableSaver(settings))
    {
    case SAVER_TEXT:
        return new TextScene(m_ui, *m_layout, settings.text);
    case SAVER_VIDEO:
        return new VideoScene(m_ui, *m_layout, video);
    case SAVER_PICTURES:
        return new SlideshowScene(m_ui, *m_layout, settings.pictures);
    default:
        return new TextScene(m_ui, *m_layout, "");
    }
}

void ScreenSaver::Run(const SaverSettings &settings)
{
    m_showing = true;
    m_input.WaitForRelease();
    SaverScene *scene = MakeScene(settings);
    if (!scene->IsUsable())
    {
        delete scene;
        scene = new TextScene(m_ui, *m_layout, "");
    }
    if (settings.keeps_music)
    {
        ShowScene(*scene);
    }
    else
    {
        const MusicPause quiet(m_music);
        ShowScene(*scene);
    }
    delete scene;
    m_input.WaitForRelease();
    m_input.StayAwake();
}

void ScreenSaver::ShowScene(SaverScene &scene)
{
    while (m_showing)
    {
        m_ui.BeginFrame();
        scene.Draw();
        m_ui.EndFrame();
        m_showing = m_showing && (!m_input.Read() || !m_input.AnyPressed());
    }
}
