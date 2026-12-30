#ifndef VIDEO_PLAYER_H_
#define VIDEO_PLAYER_H_

#include "dialog_presenter.h"
#include "music_queue.h"
#include "screen.h"
#include "video.h"
#include <string>
#include <vector>

// For FilePicker
extern const char VIDEO_EXTENSIONS[];

struct VideoPlayerParts
{
    ScreenTools tools;
    MusicQueue &music;
};

// Videos on the whole screen, with sound
class VideoPlayer : public Screen
{
  public:
    explicit VideoPlayer(const VideoPlayerParts &parts);
    void Configure(const Layout *layout);
    // Percent, for the next video
    void SetVolume(int percent)
    {
        m_volume = percent;
    }

    static bool CanShow(const std::string &path);

    // Plays the one at index until it ends. Returns the last one shown.
    size_t Run(const std::vector<std::string> &paths, size_t index);
    void Draw();

  private:
    void Load();
    // Why the file can't be played, empty if it is
    std::string Open(const std::string &path);
    void ShowNext(int step);
    void HandleButtons();
    // Its own instead of the music's, which is silent meanwhile
    void HandleMusicControl(MusicControl control);
    void TogglePause();
    bool ShowsCaption() const;
    void DrawCaption();

    Renderer &m_ui;
    GamepadInput &m_input;
    MusicQueue &m_music;
    const Layout *m_layout;
    std::vector<std::string> m_paths;
    size_t m_index;
    int m_volume;
    Video m_video;
    std::string m_problem; // Instead of the video
    bool m_caption;        // Otherwise it's only there for a moment
    DWORD m_shown_tick;
    bool m_open;
};

#endif // VIDEO_PLAYER_H_
