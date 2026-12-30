#include "startup_music.h"
#include "files.h"
#include "song_files.h"
#include "soundtrack_files.h"

// A USB drive takes a while to be found
static const int FOLDER_TRIES = 40;
static const DWORD FOLDER_WAIT_MS = 500;

StartupMusic::StartupMusic() : m_thread(NULL), m_search("", IsSong)
{
}

StartupMusic::~StartupMusic()
{
    Cancel();
}

void StartupMusic::Begin(const MusicSettings &settings)
{
    if (settings.at_start == START_MUSIC_OFF)
    {
        return;
    }
    m_settings = settings;
    m_search.SetFolder(settings.folder);
    m_thread = CreateThread(NULL, 0, SearchThread, this, 0, NULL);
}

DWORD WINAPI StartupMusic::SearchThread(LPVOID startup_music)
{
    ((StartupMusic *)startup_music)->Search();
    return 0;
}

void StartupMusic::Search()
{
    if (m_settings.at_start == START_MUSIC_SOUNDTRACKS)
    {
        m_songs = ListSoundtrackSongs();
        return;
    }
    for (int i = 0; i < FOLDER_TRIES && !m_search.IsCancelled() && !FolderExists(m_settings.folder); i++)
    {
        Sleep(FOLDER_WAIT_MS);
    }
    m_search.Run();
    m_songs = SongsOf(m_search.Paths());
}

void StartupMusic::Update(MusicQueue &music)
{
    if (m_thread == NULL || music.IsHeld() || WaitForSingleObject(m_thread, 0) != WAIT_OBJECT_0)
    {
        return;
    }
    CloseHandle(m_thread);
    m_thread = NULL;
    if (!m_songs.empty() && !music.HasSong())
    {
        music.Play(m_songs, m_settings.shuffle ? (int)(GetTickCount() % m_songs.size()) : 0);
    }
    m_songs.clear();
}

void StartupMusic::Cancel()
{
    if (m_thread != NULL)
    {
        m_search.Cancel();
        WaitForSingleObject(m_thread, INFINITE);
        CloseHandle(m_thread);
        m_thread = NULL;
    }
}
