#include "soundtrack_db.h"
#include "text_utils.h"
#include <gtest/gtest.h>

static void put(std::string &data, size_t offset, unsigned int value)
{
    for (int i = 0; i < 4; i++)
    {
        data[offset + i] = (char)(value >> (8 * i));
    }
}

static unsigned int get(const std::string &data, size_t offset)
{
    unsigned int value = 0;
    for (int i = 0; i < 4; i++)
    {
        value |= (unsigned int)(unsigned char)data[offset + i] << (8 * i);
    }
    return value;
}

static void put_name(std::string &data, size_t offset, const std::string &name)
{
    for (size_t i = 0; i < name.size(); i++)
    {
        data[offset + 2 * i] = name[i];
    }
}

static const size_t GROUPS = 101 * 512;

// Like the Xbox dashboard writes it: soundtrack i has id i and songs[i] songs,
// the song groups one after another
static std::string make_db(const std::vector<int> &songs)
{
    std::string data(GROUPS, '\0');
    put(data, 0, 1);
    put(data, 4, (unsigned int)songs.size());
    unsigned int group = 0;
    for (size_t i = 0; i < songs.size(); i++)
    {
        const size_t soundtrack = (i + 1) * 512;
        put(data, 0x0C + 4 * i, (unsigned int)i);
        put(data, soundtrack, 0x21371);
        put(data, soundtrack + 4, (unsigned int)i);
        put(data, soundtrack + 8, songs[i]);
        put(data, soundtrack + 0x15C, songs[i] * 1000);
        put_name(data, soundtrack + 0x160, "Soundtrack " + std::to_string(i));
        for (int song = 0; song < songs[i]; song++)
        {
            if (song % 6 == 0)
            {
                data += std::string(512, '\0');
                put(data, soundtrack + 0x0C + 4 * (song / 6), group);
                put(data, GROUPS + group * 512, 0x31073);
                put(data, GROUPS + group * 512 + 4, (unsigned int)i);
                put(data, GROUPS + group * 512 + 8, song / 6);
                put(data, GROUPS + group * 512 + 12, 1);
                group++;
            }
            const size_t offset = GROUPS + (group - 1) * 512;
            put(data, offset + 0x10 + 4 * (song % 6), (unsigned int)(i << 16) | song);
            put(data, offset + 0x28 + 4 * (song % 6), 1000);
            put_name(data, offset + 0x40 + 64 * (song % 6), "Track " + std::to_string(song + 1));
        }
    }
    return data;
}

static std::string track_numbers(const Soundtrack &soundtrack)
{
    std::string numbers;
    for (size_t i = 0; i < soundtrack.songs.size(); i++)
    {
        numbers += soundtrack.songs[i].name.substr(6) + " ";
    }
    return numbers;
}

TEST(SoundtrackDb, ListsSoundtracks)
{
    SoundtrackDb db;
    ASSERT_TRUE(db.Load(make_db({2, 0, 13})));
    const std::vector<Soundtrack> list = db.List();
    ASSERT_EQ(3u, list.size());
    EXPECT_EQ("Soundtrack 0", list[0].name);
    EXPECT_EQ(2u, list[0].songs.size());
    EXPECT_TRUE(list[1].songs.empty());
    ASSERT_EQ(13u, list[2].songs.size());
    EXPECT_EQ("Track 13", list[2].songs[12].name);
    EXPECT_EQ(0x2000Cu, list[2].songs[12].id);
    EXPECT_EQ(13000u, list[2].milliseconds);
}

TEST(SoundtrackDb, Renames)
{
    SoundtrackDb db;
    const std::string before = make_db({2, 7});
    ASSERT_TRUE(db.Load(before));
    EXPECT_TRUE(db.RenameSoundtrack(1, "New name"));
    EXPECT_TRUE(db.RenameSong(1, 6, std::string(40, 'x')));
    EXPECT_EQ("New name", db.List()[1].name);
    EXPECT_EQ(std::string(31, 'x'), db.List()[1].songs[6].name);
    EXPECT_FALSE(db.RenameSoundtrack(2, "x"));
    EXPECT_FALSE(db.RenameSong(1, 7, "x"));
    EXPECT_FALSE(db.RenameSong(1, -1, "x"));

    EXPECT_TRUE(db.RenameSoundtrack(1, "Soundtrack 1"));
    EXPECT_TRUE(db.RenameSong(1, 6, "Track 7"));
    EXPECT_EQ(before, db.Data());
}

TEST(SoundtrackDb, RemovesSoundtracks)
{
    SoundtrackDb db;
    ASSERT_TRUE(db.Load(make_db({2, 7, 1})));
    EXPECT_TRUE(db.RemoveSoundtrack(1));
    EXPECT_FALSE(db.RemoveSoundtrack(1));
    const std::vector<Soundtrack> list = db.List();
    ASSERT_EQ(2u, list.size());
    EXPECT_EQ("Soundtrack 2", list[1].name);
    EXPECT_EQ("Track 1", list[1].songs[0].name);
    // Its two groups are free, the others aren't
    EXPECT_EQ(1u, get(db.Data(), GROUPS + 12));
    EXPECT_EQ(0u, get(db.Data(), GROUPS + 512 + 12));
    EXPECT_EQ(0u, get(db.Data(), GROUPS + 2 * 512 + 12));
    EXPECT_EQ(1u, get(db.Data(), GROUPS + 3 * 512 + 12));

    SoundtrackDb again;
    EXPECT_TRUE(again.Load(db.Data()));
    EXPECT_TRUE(again.RemoveSoundtrack(2));
    EXPECT_TRUE(again.RemoveSoundtrack(0));
    EXPECT_TRUE(again.List().empty());
}

TEST(SoundtrackDb, RemovesSongs)
{
    SoundtrackDb db;
    ASSERT_TRUE(db.Load(make_db({7})));
    EXPECT_TRUE(db.RemoveSong(0, 2));
    EXPECT_EQ("1 2 4 5 6 7 ", track_numbers(db.List()[0]));
    EXPECT_EQ(6000u, db.List()[0].milliseconds);
    EXPECT_EQ(1u, get(db.Data(), GROUPS + 12));
    EXPECT_EQ(0u, get(db.Data(), GROUPS + 512 + 12));
    EXPECT_FALSE(db.RemoveSong(0, 6));
    for (int i = 0; i < 6; i++)
    {
        EXPECT_TRUE(db.RemoveSong(0, 0));
    }
    EXPECT_FALSE(db.RemoveSong(0, 0));
    EXPECT_EQ(0u, db.List()[0].milliseconds);
    EXPECT_EQ(0u, get(db.Data(), GROUPS + 12));
}

TEST(SoundtrackDb, SwapsSongs)
{
    SoundtrackDb db;
    ASSERT_TRUE(db.Load(make_db({8})));
    EXPECT_TRUE(db.SwapSongs(0, 5, 6));
    EXPECT_EQ("1 2 3 4 5 7 6 8 ", track_numbers(db.List()[0]));
    EXPECT_EQ(6u, db.List()[0].songs[5].id);
    EXPECT_FALSE(db.SwapSongs(0, 7, 8));
}

static SoundtrackSong song_named(const char *name)
{
    const SoundtrackSong song = {99, 2000, name};
    return song;
}

TEST(SoundtrackDb, StartsAnEmptyList)
{
    SoundtrackDb db;
    unsigned int id = 9;
    EXPECT_TRUE(db.AddSoundtrack("Mine", id));
    EXPECT_EQ(0u, id);
    SoundtrackDb again;
    ASSERT_TRUE(again.Load(db.Data()));
    EXPECT_EQ("Mine", again.List()[0].name);
}

TEST(SoundtrackDb, AddsSoundtracksWithNewIds)
{
    SoundtrackDb db;
    unsigned int id = 0;
    ASSERT_TRUE(db.Load(make_db({1, 1})));
    EXPECT_TRUE(db.AddSoundtrack("Third", id));
    EXPECT_EQ(2u, id);
    EXPECT_TRUE(db.RemoveSoundtrack(2));
    EXPECT_TRUE(db.AddSoundtrack("Fourth", id));
    EXPECT_EQ(3u, id);
}

TEST(SoundtrackDb, HasRoomForAHundred)
{
    SoundtrackDb db;
    unsigned int id = 0;
    for (int i = 0; i < 100; i++)
    {
        EXPECT_TRUE(db.AddSoundtrack("x", id));
    }
    EXPECT_FALSE(db.AddSoundtrack("x", id));
}

TEST(SoundtrackDb, AddsSongs)
{
    SoundtrackDb db;
    unsigned int id = 0;
    ASSERT_TRUE(db.Load(make_db({6, 1})));
    EXPECT_TRUE(db.AddSong(0, song_named("Mine"), id));
    EXPECT_EQ(6u, id);
    EXPECT_TRUE(db.AddSong(0, song_named("Track 1"), id));
    EXPECT_FALSE(db.AddSong(5, song_named("x"), id));

    SoundtrackDb again;
    ASSERT_TRUE(again.Load(db.Data()));
    const Soundtrack soundtrack = again.List()[0];
    ASSERT_EQ(8u, soundtrack.songs.size());
    EXPECT_EQ("Mine", soundtrack.songs[6].name);
    EXPECT_EQ("Track 8", soundtrack.songs[7].name);
    EXPECT_EQ(10000u, soundtrack.milliseconds);
    // In a new group, the third
    EXPECT_EQ(2u, get(db.Data(), 512 + 0x0C + 4));
    EXPECT_EQ(1u, get(db.Data(), GROUPS + 2 * 512 + 8));
}

TEST(SoundtrackDb, UsesFreeGroupsAgain)
{
    SoundtrackDb db;
    unsigned int id = 0;
    ASSERT_TRUE(db.Load(make_db({1, 6})));
    const size_t size = db.Data().size();
    EXPECT_TRUE(db.RemoveSoundtrack(0));
    EXPECT_TRUE(db.AddSong(1, song_named("Mine"), id));
    EXPECT_EQ(size, db.Data().size());
    EXPECT_EQ(1u, get(db.Data(), GROUPS + 4)); // Now the other's
}

TEST(SoundtrackDb, SuggestsAFreeName)
{
    SoundtrackDb db;
    ASSERT_TRUE(db.Load(make_db({0, 0, 0})));
    EXPECT_EQ("Soundtrack 3", FreeSoundtrackName(db.List()));
}

TEST(SoundtrackDb, RefusesDamagedFiles)
{
    SoundtrackDb db;
    const std::string good = make_db({7, 1});
    EXPECT_FALSE(db.Load(""));
    EXPECT_FALSE(db.Load(good.substr(0, GROUPS - 1)));
    EXPECT_FALSE(db.Load(good.substr(0, GROUPS + 512))); // A group is missing
    std::string bad = good;
    put(bad, 4, 101);
    EXPECT_FALSE(db.Load(bad));
    bad = good;
    put(bad, 512 + 8, 501);
    EXPECT_FALSE(db.Load(bad));
    bad = good;
    put(bad, 512 + 0x0C, 0xFFFFFFFF);
    EXPECT_FALSE(db.Load(bad));
    EXPECT_TRUE(db.List().empty());
    EXPECT_FALSE(db.RemoveSoundtrack(0));
}

TEST(SoundtrackDb, NamesFilesAndTimes)
{
    EXPECT_EQ("0003\\00030012.wma", SongFileName(3, 0x30012));
    EXPECT_EQ("0:00", FormatDuration(0));
    EXPECT_EQ("3:07", FormatDuration(187200));
    EXPECT_EQ("1:02:45", FormatDuration(3765000));
}
