#ifndef SOUNDTRACK_DB_H_
#define SOUNDTRACK_DB_H_

// ST.DB, the Xbox dashboard's list of the soundtracks copied from audio CDs.
// No XDK headers.

#include <string>
#include <vector>

// Without the end. Names are kept in Latin-1; other characters read as '?'.
const size_t SOUNDTRACK_NAME_MAX = 31;

struct SoundtrackSong
{
    unsigned int id;
    unsigned int milliseconds;
    std::string name;
};

struct Soundtrack
{
    unsigned int id;
    unsigned int milliseconds;
    std::string name;
    std::vector<SoundtrackSong> songs;
};

// The file in memory. The changes return false, and change nothing, for a
// soundtrack or song that isn't there.
class SoundtrackDb
{
  public:
    // False if data isn't such a file, or is damaged
    bool Load(const std::string &data);
    const std::string &Data() const
    {
        return m_data;
    }

    std::vector<Soundtrack> List() const;
    // At the end of the list. False, and nothing changed, if it's full.
    bool AddSoundtrack(const std::string &name, unsigned int &id);
    // At the soundtrack's end, with an id of its own. "Track 3" gets its new number.
    bool AddSong(unsigned int soundtrack_id, const SoundtrackSong &song, unsigned int &id);
    bool RenameSoundtrack(unsigned int id, const std::string &name);
    bool RemoveSoundtrack(unsigned int id);
    bool RenameSong(unsigned int id, int song, const std::string &name);
    bool RemoveSong(unsigned int id, int song);
    bool SwapSongs(unsigned int id, int song, int other);

  private:
    unsigned int Get(size_t offset) const;
    void Put(size_t offset, unsigned int value);
    std::string GetName(size_t offset) const;
    void PutName(size_t offset, const std::string &name);

    // 0 if there is none
    size_t FindSoundtrack(unsigned int id) const;
    int SongCount(size_t soundtrack) const;
    size_t GroupOffset(size_t soundtrack, int group) const;
    // One of a song's fields
    size_t SongField(size_t soundtrack, int song, size_t first, size_t size) const;
    // The first one that isn't used, or a new one at the end
    unsigned int TakeGroup(unsigned int soundtrack_id, int place);
    void MoveSong(size_t soundtrack, int from, int to);
    bool IsValid() const;

    std::string m_data;
};

// "Soundtrack 1", or the first number that isn't taken
std::string FreeSoundtrackName(const std::vector<Soundtrack> &soundtracks);

// "0003\00030012.wma", in the folder of ST.DB
std::string SoundtrackFolderName(unsigned int id);
std::string SongFileName(unsigned int soundtrack_id, unsigned int song_id);

#endif // SOUNDTRACK_DB_H_
