#include "soundtrack_db.h"
#include "text_utils.h"
#include <algorithm>

// The file is made of sectors: the header, one for each of 100 soundtracks in
// the order of the list, then groups of up to six songs. Numbers are little
// endian, names UTF-16.
static const size_t SECTOR = 0x200;
static const unsigned int SOUNDTRACKS_MAX = 100;
static const int SONGS_MAX = 500;
static const int SONGS_PER_GROUP = 6;
static const size_t FIRST_GROUP = (SOUNDTRACKS_MAX + 1) * SECTOR;
static const unsigned int SOUNDTRACK_MARK = 0x00021371;
static const unsigned int GROUP_MARK = 0x00031073;

static const size_t HEADER_VERSION = 0x00;
static const size_t HEADER_COUNT = 0x04;
static const size_t HEADER_NEXT_ID = 0x08;
static const size_t HEADER_IDS = 0x0C;
static const size_t HEADER_NEXT_SONG = 0x19C;

static const size_t SOUNDTRACK_ID = 0x04;
static const size_t SOUNDTRACK_SONGS = 0x08;
static const size_t SOUNDTRACK_GROUPS = 0x0C;
static const size_t SOUNDTRACK_TIME = 0x15C;
static const size_t SOUNDTRACK_NAME = 0x160;

static const size_t GROUP_SOUNDTRACK = 0x04;
static const size_t GROUP_PLACE = 0x08;
static const size_t GROUP_IN_USE = 0x0C;
static const size_t GROUP_SONG_IDS = 0x10;
static const size_t GROUP_SONG_TIMES = 0x28;
static const size_t GROUP_SONG_NAMES = 0x40;

static const size_t NUMBER_SIZE = 4;
static const unsigned int SONG_SERIAL_BITS = 16; // A song's id has its soundtrack's above them
static const unsigned int SONG_SERIAL_MAX = 0xFFFF;
static const size_t NAME_SIZE = 0x40;

unsigned int SoundtrackDb::Get(size_t offset) const
{
    unsigned int value = 0;
    for (size_t i = 0; i < NUMBER_SIZE; i++)
    {
        value |= (unsigned int)(unsigned char)m_data[offset + i] << (8 * i);
    }
    return value;
}

void SoundtrackDb::Put(size_t offset, unsigned int value)
{
    for (size_t i = 0; i < NUMBER_SIZE; i++)
    {
        m_data[offset + i] = (char)(value >> (8 * i));
    }
}

std::string SoundtrackDb::GetName(size_t offset) const
{
    std::string name;
    for (size_t i = 0; i < NAME_SIZE; i += 2)
    {
        const unsigned int c = (unsigned char)m_data[offset + i] | ((unsigned int)(unsigned char)m_data[offset + i + 1] << 8);
        if (c == 0)
        {
            break;
        }
        name += (c < 256) ? (char)c : '?';
    }
    return name;
}

void SoundtrackDb::PutName(size_t offset, const std::string &name)
{
    m_data.replace(offset, NAME_SIZE, std::string(NAME_SIZE, '\0'));
    for (size_t i = 0; i < name.size() && i < SOUNDTRACK_NAME_MAX; i++)
    {
        m_data[offset + 2 * i] = name[i];
    }
}

bool SoundtrackDb::Load(const std::string &data)
{
    m_data = data;
    if (!IsValid())
    {
        m_data.erase();
    }
    return !m_data.empty();
}

// So nothing else has to check where a number from the file leads
bool SoundtrackDb::IsValid() const
{
    if (m_data.size() < FIRST_GROUP || Get(HEADER_VERSION) != 1 || Get(HEADER_COUNT) > SOUNDTRACKS_MAX)
    {
        return false;
    }
    const size_t groups_in_file = (m_data.size() - FIRST_GROUP) / SECTOR;
    for (unsigned int i = 0; i < Get(HEADER_COUNT); i++)
    {
        const size_t soundtrack = (i + 1) * SECTOR;
        if (Get(soundtrack) != SOUNDTRACK_MARK || Get(soundtrack + SOUNDTRACK_ID) != Get(HEADER_IDS + i * NUMBER_SIZE) ||
            Get(soundtrack + SOUNDTRACK_SONGS) > (unsigned int)SONGS_MAX)
        {
            return false;
        }
        for (int song = 0; song < SongCount(soundtrack); song += SONGS_PER_GROUP)
        {
            const unsigned int group = Get(soundtrack + SOUNDTRACK_GROUPS + song / SONGS_PER_GROUP * NUMBER_SIZE);
            if (group >= groups_in_file || Get(FIRST_GROUP + group * SECTOR) != GROUP_MARK)
            {
                return false;
            }
        }
    }
    return true;
}

size_t SoundtrackDb::FindSoundtrack(unsigned int id) const
{
    for (unsigned int i = 0; !m_data.empty() && i < Get(HEADER_COUNT); i++)
    {
        if (Get(HEADER_IDS + i * NUMBER_SIZE) == id)
        {
            return (i + 1) * SECTOR;
        }
    }
    return 0;
}

int SoundtrackDb::SongCount(size_t soundtrack) const
{
    return (soundtrack == 0) ? 0 : (int)Get(soundtrack + SOUNDTRACK_SONGS);
}

size_t SoundtrackDb::GroupOffset(size_t soundtrack, int group) const
{
    return FIRST_GROUP + Get(soundtrack + SOUNDTRACK_GROUPS + group * NUMBER_SIZE) * SECTOR;
}

size_t SoundtrackDb::SongField(size_t soundtrack, int song, size_t first, size_t size) const
{
    return GroupOffset(soundtrack, song / SONGS_PER_GROUP) + first + song % SONGS_PER_GROUP * size;
}

std::vector<Soundtrack> SoundtrackDb::List() const
{
    std::vector<Soundtrack> soundtracks;
    for (unsigned int i = 0; !m_data.empty() && i < Get(HEADER_COUNT); i++)
    {
        const size_t offset = (i + 1) * SECTOR;
        Soundtrack soundtrack;
        soundtrack.id = Get(offset + SOUNDTRACK_ID);
        soundtrack.milliseconds = Get(offset + SOUNDTRACK_TIME);
        soundtrack.name = GetName(offset + SOUNDTRACK_NAME);
        for (int song = 0; song < SongCount(offset); song++)
        {
            SoundtrackSong entry;
            entry.id = Get(SongField(offset, song, GROUP_SONG_IDS, NUMBER_SIZE));
            entry.milliseconds = Get(SongField(offset, song, GROUP_SONG_TIMES, NUMBER_SIZE));
            entry.name = GetName(SongField(offset, song, GROUP_SONG_NAMES, NAME_SIZE));
            soundtrack.songs.push_back(entry);
        }
        soundtracks.push_back(soundtrack);
    }
    return soundtracks;
}

bool SoundtrackDb::AddSoundtrack(const std::string &name, unsigned int &id)
{
    if (m_data.empty())
    {
        m_data.assign(FIRST_GROUP, '\0');
        Put(HEADER_VERSION, 1);
    }
    const unsigned int count = Get(HEADER_COUNT);
    if (count == SOUNDTRACKS_MAX)
    {
        return false;
    }
    id = Get(HEADER_NEXT_ID);
    for (unsigned int i = 0; i < count; i++)
    {
        id = std::max(id, Get(HEADER_IDS + i * NUMBER_SIZE) + 1);
    }
    const size_t soundtrack = (count + 1) * SECTOR;
    m_data.replace(soundtrack, SECTOR, std::string(SECTOR, '\0'));
    Put(soundtrack, SOUNDTRACK_MARK);
    Put(soundtrack + SOUNDTRACK_ID, id);
    PutName(soundtrack + SOUNDTRACK_NAME, name);
    Put(HEADER_IDS + count * NUMBER_SIZE, id);
    Put(HEADER_COUNT, count + 1);
    Put(HEADER_NEXT_ID, id + 1);
    return true;
}

unsigned int SoundtrackDb::TakeGroup(unsigned int soundtrack_id, int place)
{
    unsigned int group = 0;
    const unsigned int count = (unsigned int)((m_data.size() - FIRST_GROUP) / SECTOR);
    while (group < count && (Get(FIRST_GROUP + group * SECTOR) != GROUP_MARK || Get(FIRST_GROUP + group * SECTOR + GROUP_IN_USE) != 0))
    {
        group++;
    }
    const size_t offset = FIRST_GROUP + group * SECTOR;
    m_data.resize(std::max(m_data.size(), offset + SECTOR));
    m_data.replace(offset, SECTOR, std::string(SECTOR, '\0'));
    Put(offset, GROUP_MARK);
    Put(offset + GROUP_SOUNDTRACK, soundtrack_id);
    Put(offset + GROUP_PLACE, place);
    Put(offset + GROUP_IN_USE, 1);
    return group;
}

// "Track 3" is the third song's name until someone changes it
static std::string name_at(const std::string &name, int place)
{
    const std::string start = "Track ";
    const bool is_number = name.size() > start.size() && name.find_first_not_of("0123456789", start.size()) == std::string::npos;
    return (is_number && name.compare(0, start.size(), start) == 0) ? start + FormatText("%d", place + 1) : name;
}

bool SoundtrackDb::AddSong(unsigned int soundtrack_id, const SoundtrackSong &song, unsigned int &id)
{
    const size_t soundtrack = FindSoundtrack(soundtrack_id);
    const int place = SongCount(soundtrack);
    unsigned int serial = m_data.empty() ? 0 : Get(HEADER_NEXT_SONG);
    for (int i = 0; i < place; i++)
    {
        serial = std::max(serial, (Get(SongField(soundtrack, i, GROUP_SONG_IDS, NUMBER_SIZE)) & SONG_SERIAL_MAX) + 1);
    }
    if (soundtrack == 0 || place == SONGS_MAX || serial > SONG_SERIAL_MAX)
    {
        return false;
    }
    if (place % SONGS_PER_GROUP == 0)
    {
        const int group = place / SONGS_PER_GROUP;
        Put(soundtrack + SOUNDTRACK_GROUPS + group * NUMBER_SIZE, TakeGroup(soundtrack_id, group));
    }
    id = (soundtrack_id << SONG_SERIAL_BITS) | serial;
    Put(SongField(soundtrack, place, GROUP_SONG_IDS, NUMBER_SIZE), id);
    Put(SongField(soundtrack, place, GROUP_SONG_TIMES, NUMBER_SIZE), song.milliseconds);
    PutName(SongField(soundtrack, place, GROUP_SONG_NAMES, NAME_SIZE), name_at(song.name, place));
    Put(soundtrack + SOUNDTRACK_SONGS, place + 1);
    Put(soundtrack + SOUNDTRACK_TIME, Get(soundtrack + SOUNDTRACK_TIME) + song.milliseconds);
    Put(HEADER_NEXT_SONG, serial + 1);
    return true;
}

bool SoundtrackDb::RenameSoundtrack(unsigned int id, const std::string &name)
{
    const size_t soundtrack = FindSoundtrack(id);
    if (soundtrack != 0)
    {
        PutName(soundtrack + SOUNDTRACK_NAME, name);
    }
    return soundtrack != 0;
}

bool SoundtrackDb::RemoveSoundtrack(unsigned int id)
{
    const size_t soundtrack = FindSoundtrack(id);
    if (soundtrack == 0)
    {
        return false;
    }
    for (int song = 0; song < SongCount(soundtrack); song += SONGS_PER_GROUP)
    {
        Put(GroupOffset(soundtrack, song / SONGS_PER_GROUP) + GROUP_IN_USE, 0);
    }
    const unsigned int last = Get(HEADER_COUNT) - 1;
    for (unsigned int i = (unsigned int)(soundtrack / SECTOR) - 1; i < last; i++)
    {
        Put(HEADER_IDS + i * NUMBER_SIZE, Get(HEADER_IDS + (i + 1) * NUMBER_SIZE));
        m_data.replace((i + 1) * SECTOR, SECTOR, m_data.substr((i + 2) * SECTOR, SECTOR));
    }
    Put(HEADER_IDS + last * NUMBER_SIZE, 0);
    Put(HEADER_COUNT, last);
    return true;
}

bool SoundtrackDb::RenameSong(unsigned int id, int song, const std::string &name)
{
    const size_t soundtrack = FindSoundtrack(id);
    if (song < 0 || song >= SongCount(soundtrack))
    {
        return false;
    }
    PutName(SongField(soundtrack, song, GROUP_SONG_NAMES, NAME_SIZE), name);
    return true;
}

// Over the one at to
void SoundtrackDb::MoveSong(size_t soundtrack, int from, int to)
{
    Put(SongField(soundtrack, to, GROUP_SONG_IDS, NUMBER_SIZE), Get(SongField(soundtrack, from, GROUP_SONG_IDS, NUMBER_SIZE)));
    Put(SongField(soundtrack, to, GROUP_SONG_TIMES, NUMBER_SIZE), Get(SongField(soundtrack, from, GROUP_SONG_TIMES, NUMBER_SIZE)));
    const std::string name = m_data.substr(SongField(soundtrack, from, GROUP_SONG_NAMES, NAME_SIZE), NAME_SIZE);
    m_data.replace(SongField(soundtrack, to, GROUP_SONG_NAMES, NAME_SIZE), NAME_SIZE, name);
}

bool SoundtrackDb::RemoveSong(unsigned int id, int song)
{
    const size_t soundtrack = FindSoundtrack(id);
    const int last = SongCount(soundtrack) - 1;
    if (song < 0 || song > last)
    {
        return false;
    }
    Put(soundtrack + SOUNDTRACK_TIME, Get(soundtrack + SOUNDTRACK_TIME) - Get(SongField(soundtrack, song, GROUP_SONG_TIMES, NUMBER_SIZE)));
    for (int i = song; i < last; i++)
    {
        MoveSong(soundtrack, i + 1, i);
    }
    // The last group was only for that one
    if (last % SONGS_PER_GROUP == 0)
    {
        Put(GroupOffset(soundtrack, last / SONGS_PER_GROUP) + GROUP_IN_USE, 0);
    }
    Put(soundtrack + SOUNDTRACK_SONGS, last);
    return true;
}

bool SoundtrackDb::SwapSongs(unsigned int id, int song, int other)
{
    const size_t soundtrack = FindSoundtrack(id);
    const int count = SongCount(soundtrack);
    if (song < 0 || other < 0 || song >= count || other >= count)
    {
        return false;
    }
    const unsigned int song_id = Get(SongField(soundtrack, song, GROUP_SONG_IDS, NUMBER_SIZE));
    const unsigned int time = Get(SongField(soundtrack, song, GROUP_SONG_TIMES, NUMBER_SIZE));
    const std::string name = m_data.substr(SongField(soundtrack, song, GROUP_SONG_NAMES, NAME_SIZE), NAME_SIZE);
    MoveSong(soundtrack, other, song);
    Put(SongField(soundtrack, other, GROUP_SONG_IDS, NUMBER_SIZE), song_id);
    Put(SongField(soundtrack, other, GROUP_SONG_TIMES, NUMBER_SIZE), time);
    m_data.replace(SongField(soundtrack, other, GROUP_SONG_NAMES, NAME_SIZE), NAME_SIZE, name);
    return true;
}

std::string FreeSoundtrackName(const std::vector<Soundtrack> &soundtracks)
{
    std::string name;
    bool taken = true;
    for (int number = 1; taken; number++)
    {
        name = FormatText("Soundtrack %d", number);
        taken = false;
        for (size_t i = 0; i < soundtracks.size(); i++)
        {
            taken = taken || EqualsIgnoreCase(soundtracks[i].name, name);
        }
    }
    return name;
}

std::string SoundtrackFolderName(unsigned int id)
{
    return FormatText("%04x", id);
}

std::string SongFileName(unsigned int soundtrack_id, unsigned int song_id)
{
    return SoundtrackFolderName(soundtrack_id) + FormatText("\\%08x.wma", song_id);
}
