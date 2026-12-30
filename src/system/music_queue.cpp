#include "music_queue.h"
#include "path_utils.h"
#include "text_utils.h"

static const unsigned int JUST_BEGUN_MS = 3000;

MusicQueue::MusicQueue() : m_shuffle(false), m_repeat(REPEAT_ALL), m_has_song(false), m_is_held(false), m_failures(0), m_direction(1)
{
}

void MusicQueue::Configure(bool shuffle, RepeatMode repeat)
{
    m_repeat = repeat;
    if (shuffle == m_shuffle)
    {
        return;
    }
    m_shuffle = shuffle;
    if (m_shuffle)
    {
        m_order.Shuffle(GetTickCount());
    }
    else
    {
        m_order.Unshuffle();
    }
}

void MusicQueue::Play(const std::vector<Song> &songs, int first)
{
    Stop();
    if (songs.empty())
    {
        return;
    }
    m_songs = songs;
    m_order.Start((int)songs.size(), first);
    if (m_shuffle)
    {
        m_order.Shuffle(GetTickCount());
    }
    m_direction = 1;
    ForgetFailures();
    PlayCurrent();
}

SongTags MusicQueue::Tags() const
{
    const Song &song = m_songs[m_order.Current()];
    SongTags tags = m_player.Tags();
    if (tags.title.empty())
    {
        tags.title = song.name.empty() ? FileNameOf(song.path) : song.name;
    }
    if (tags.album.empty())
    {
        tags.album = song.album;
    }
    return tags;
}

void MusicQueue::ForgetFailures()
{
    m_failures = 0;
    m_failed_path.erase();
}

void MusicQueue::PlayCurrent()
{
    m_player.Play(SongPath());
    m_has_song = true;
}

void MusicQueue::Stop()
{
    m_player.Stop();
    m_has_song = false;
}

void MusicQueue::StopIn(const std::string &path)
{
    if (m_has_song && IsSameOrInside(SongPath(), path))
    {
        Stop();
    }
}

void MusicQueue::TogglePause()
{
    if (m_has_song)
    {
        m_player.SetPaused(!m_player.IsPaused());
    }
}

void MusicQueue::Step(int step)
{
    if (m_order.Step(step, m_repeat != REPEAT_OFF))
    {
        PlayCurrent();
    }
    else
    {
        Stop();
    }
}

void MusicQueue::Next()
{
    if (m_has_song)
    {
        m_direction = 1;
        ForgetFailures();
        Step(m_direction);
    }
}

bool MusicQueue::IsInFolder(const std::string &folder) const
{
    return EqualsIgnoreCase(ParentPath(SongPath()), folder);
}

void MusicQueue::SkipFolder(int step)
{
    if (!m_has_song)
    {
        return;
    }
    const std::string old_folder = ParentPath(SongPath());
    for (size_t i = 0; i < m_songs.size() && IsInFolder(old_folder); i++)
    {
        m_order.Step(step, true);
    }
    if (IsInFolder(old_folder))
    {
        return;
    }
    // Backwards it's at the folder's last song now
    const std::string folder = ParentPath(SongPath());
    while (step < 0 && IsInFolder(folder))
    {
        m_order.Step(-1, true);
        if (!IsInFolder(folder))
        {
            m_order.Step(1, true);
            break;
        }
    }
    m_direction = step;
    ForgetFailures();
    PlayCurrent();
}

void MusicQueue::Previous()
{
    if (!m_has_song)
    {
        return;
    }
    if (m_player.Milliseconds() < JUST_BEGUN_MS)
    {
        m_order.Step(-1, m_repeat != REPEAT_OFF);
    }
    m_direction = -1;
    ForgetFailures();
    PlayCurrent();
}

void MusicQueue::Update()
{
    if (!m_has_song || m_is_held || m_player.IsPlaying())
    {
        return;
    }
    if (m_player.HasFailed())
    {
        m_failed_path = SongPath();
        m_failures++;
    }
    else
    {
        m_direction = 1;
        ForgetFailures();
    }
    if (m_failures >= m_songs.size())
    {
        Stop();
    }
    else if (m_repeat == REPEAT_SONG && !m_player.HasFailed())
    {
        PlayCurrent();
    }
    else
    {
        Step(m_direction);
    }
}

MusicPause::MusicPause(MusicQueue &music) : m_music(music), m_was_playing(music.IsPlaying()), m_was_held(music.m_is_held)
{
    m_music.m_is_held = true;
    if (m_was_playing)
    {
        m_music.TogglePause();
    }
}

MusicPause::~MusicPause()
{
    m_music.m_is_held = m_was_held;
    if (m_was_playing && !m_music.IsPlaying())
    {
        m_music.TogglePause();
    }
}
