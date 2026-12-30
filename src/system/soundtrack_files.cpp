#include "soundtrack_files.h"
#include "files.h"
#include "path_utils.h"

static const char SOUNDTRACKS_FOLDER[] = "E:\\TDATA\\fffe0000\\music";
static const char DATABASE_NAME[] = "ST.DB";
static const size_t DATABASE_MAX = 8 * 1024 * 1024;

static std::string database_path()
{
    return JoinPath(SOUNDTRACKS_FOLDER, DATABASE_NAME);
}

std::string SoundtrackFolder(unsigned int soundtrack)
{
    return JoinPath(SOUNDTRACKS_FOLDER, SoundtrackFolderName(soundtrack));
}

std::string SoundtrackSongPath(unsigned int soundtrack, unsigned int song)
{
    return JoinPath(SOUNDTRACKS_FOLDER, SongFileName(soundtrack, song));
}

// The power can go while the list is saved, just before the new file gets its
// name. False if there is no such file, or it isn't a list.
static bool finish_saving()
{
    const std::string unsaved = UnsavedTextFile(database_path());
    std::string data;
    SoundtrackDb db;
    return FileExists(unsaved) && ReadTextFile(unsaved, DATABASE_MAX, data) && db.Load(data) && RenameItem(unsaved, database_path());
}

bool LoadSoundtracks(SoundtrackDb &db)
{
    std::string data;
    db = SoundtrackDb();
    if (!FileExists(database_path()) && !finish_saving())
    {
        return true;
    }
    return ReadTextFile(database_path(), DATABASE_MAX, data) && db.Load(data);
}

bool SaveSoundtracks(const SoundtrackDb &db)
{
    return WriteTextFile(database_path(), db.Data());
}

std::vector<Song> ListSoundtrackSongs()
{
    std::vector<Song> songs;
    SoundtrackDb db;
    LoadSoundtracks(db);
    const std::vector<Soundtrack> soundtracks = db.List();
    for (size_t i = 0; i < soundtracks.size(); i++)
    {
        for (size_t j = 0; j < soundtracks[i].songs.size(); j++)
        {
            const SoundtrackSong &entry = soundtracks[i].songs[j];
            const Song song = {SoundtrackSongPath(soundtracks[i].id, entry.id), entry.name, soundtracks[i].name};
            songs.push_back(song);
        }
    }
    return songs;
}
