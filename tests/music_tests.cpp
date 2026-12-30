#include "cd_album.h"
#include "dash_config.h"
#include "path_utils.h"
#include "play_order.h"
#include "song_tags.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <string.h>

// Which song comes next

static std::vector<int> play_all(PlayOrder &order)
{
    std::vector<int> songs(1, order.Current());
    while (order.Step(1, false))
    {
        songs.push_back(order.Current());
    }
    return songs;
}

TEST(PlayOrders, GoOnFromTheFirst)
{
    PlayOrder order;
    order.Start(4, 2);
    EXPECT_EQ((std::vector<int>{2, 3}), play_all(order));
}

TEST(PlayOrders, WrapAroundWhenAsked)
{
    PlayOrder order;
    order.Start(3, 2);
    EXPECT_TRUE(order.Step(1, true));
    EXPECT_EQ(0, order.Current());
    EXPECT_TRUE(order.Step(-1, true));
    EXPECT_EQ(2, order.Current());
}

TEST(PlayOrders, StayAtTheEnd)
{
    PlayOrder order;
    order.Start(3, 0);
    EXPECT_FALSE(order.Step(-1, false));
    EXPECT_EQ(0, order.Current());
}

TEST(PlayOrders, HaveNothingWithoutSongs)
{
    PlayOrder order;
    order.Shuffle(1);
    EXPECT_FALSE(order.Step(1, true));
}

TEST(PlayOrders, ShuffledBeginWithTheSameSong)
{
    PlayOrder order;
    order.Start(50, 20);
    order.Shuffle(3);
    EXPECT_EQ(20, order.Current());
}

TEST(PlayOrders, ShuffledHaveEverySongOnce)
{
    PlayOrder order;
    order.Start(50, 20);
    order.Shuffle(3);
    std::vector<int> songs = play_all(order);
    EXPECT_FALSE(std::is_sorted(songs.begin(), songs.end()));
    std::sort(songs.begin(), songs.end());
    ASSERT_EQ(50u, songs.size());
    EXPECT_EQ(0, songs.front());
    EXPECT_TRUE(std::adjacent_find(songs.begin(), songs.end()) == songs.end());
}

TEST(PlayOrders, UnshuffledGoOnAfterTheSong)
{
    PlayOrder order;
    order.Start(5, 1);
    order.Shuffle(3);
    order.Unshuffle();
    EXPECT_EQ((std::vector<int>{1, 2, 3, 4}), play_all(order));
}

// Settings

TEST(MusicConfig, IsReadAndWritten)
{
    DashConfig config;
    DashPreferences preferences = config.Preferences();
    preferences.music.folder = "P:\\Songs";
    preferences.music.shuffle = true;
    preferences.music.repeat = REPEAT_SONG;
    config.SetPreferences(preferences);
    DashConfig again;
    ParseError error;
    ASSERT_TRUE(again.Parse(config.Format(), error));
    EXPECT_TRUE(preferences == again.Preferences());
}

TEST(MusicConfig, HasDefaultsInAnOldConfig)
{
    DashConfig config;
    ParseError error;
    ASSERT_TRUE(config.Parse("{\"menu\": []}", error));
    EXPECT_EQ("E:\\Music", config.Preferences().music.folder);
    EXPECT_EQ(REPEAT_ALL, config.Preferences().music.repeat);
}

// An audio CD's names

static const CdTrack g_Track = {3, 0, 750};

TEST(CdAlbums, HaveAnArtistAndATitle)
{
    const std::vector<std::string> expected = {"TITLE=Track 3", "TRACKNUMBER=3", "ARTIST=Somebody", "ALBUM=Something - live"};
    EXPECT_EQ(expected, CdAlbum(" Somebody - Something - live ").TagsOf(g_Track));
}

TEST(CdAlbums, CanHaveOnlyATitle)
{
    const std::vector<std::string> expected = {"TITLE=Track 3", "TRACKNUMBER=3", "ALBUM=Caf\xC3\xA9"};
    EXPECT_EQ(expected, CdAlbum("Caf\xE9").TagsOf(g_Track));
}

TEST(CdAlbums, HaveFoldersEveryDriveCanStore)
{
    EXPECT_EQ("AC_DC - What_ No_ 1", CdAlbum("AC/DC - What? No: 1...").FolderName());
}

TEST(CdAlbums, HaveFoldersThatArentTooLong)
{
    EXPECT_TRUE(IsValidFatxName(CdAlbum(std::string(100, 'x')).FolderName()));
}

TEST(CdAlbums, AlwaysHaveAFolder)
{
    EXPECT_EQ("Audio CD", CdAlbum(" ... ").FolderName());
}

TEST(CdAlbums, NumberTheirFiles)
{
    EXPECT_EQ("Track 03.flac", CdTrackFileName(g_Track));
}

// Tags

static std::string big_endian(size_t number, int bits)
{
    std::string text;
    for (int i = 3; i >= 0; i--)
    {
        text += (char)(number >> (i * bits) & ((1 << bits) - 1));
    }
    return text;
}

static std::string id3_frame(const std::string &name, const std::string &text, int size_bits, char flags = 0)
{
    return name + big_endian(text.size(), size_bits) + std::string(1, '\0') + flags + text;
}

static SongTags read_id3(char version, char flags, const std::string &frames)
{
    const std::string tag = std::string("ID3") + version + '\0' + flags + big_endian(frames.size(), 7) + frames;
    SongTags tags;
    ReadId3v2((const unsigned char *)tag.data(), tag.size(), tags);
    return tags;
}

static const std::string ZERO(1, '\0');

TEST(Id3Tags, AreReadInLatin1)
{
    const SongTags tags = read_id3(3, 0, id3_frame("TIT2", ZERO + "Caf\xE9", 8) + id3_frame("TPE1", ZERO + "Me", 8) + id3_frame("TALB", ZERO + "It", 8));
    EXPECT_EQ("Caf\xE9", tags.title);
    EXPECT_EQ("Me", tags.artist);
    EXPECT_EQ("It", tags.album);
}

TEST(Id3Tags, AreReadInUtf16)
{
    EXPECT_EQ("Hi", read_id3(3, 0, id3_frame("TIT2", std::string("\x01\xFF\xFEH\0i\0\0\0", 9), 8)).title);
    EXPECT_EQ("Hi", read_id3(3, 0, id3_frame("TIT2", std::string("\x01\xFE\xFF\0H\0i", 7), 8)).title);
    EXPECT_EQ("Hi", read_id3(4, 0, id3_frame("TIT2", std::string("\x02\0H\0i", 5), 7)).title);
}

TEST(Id3Tags, AreReadInUtf8)
{
    EXPECT_EQ("Caf\xE9",
              read_id3(4,
                       0,
                       id3_frame("TIT2",
                                 "\x03"
                                 "Caf\xC3\xA9",
                                 7))
                  .title);
}

TEST(Id3Tags, HaveSizesOfTheirVersion)
{
    const std::string picture(200, 'x');
    EXPECT_EQ("A", read_id3(3, 0, id3_frame("APIC", picture, 8) + id3_frame("TIT2", ZERO + "A", 8)).title);
    EXPECT_EQ("A", read_id3(4, 0, id3_frame("APIC", picture, 7) + id3_frame("TIT2", ZERO + "A", 7)).title);
}

TEST(Id3Tags, AreReadInTheirFirstVersion)
{
    EXPECT_EQ("Old", read_id3(2, 0, std::string("TT2\0\0\x04\0Old", 10)).title);
}

TEST(Id3Tags, AreReadUnsynchronized)
{
    const std::string text("\x01\xFF\0\xFEH\0i\0", 8);
    // Before 2.4 the size is without the extra zeros
    EXPECT_EQ("Hi", read_id3(3, '\x80', "TIT2" + big_endian(text.size() - 1, 8) + std::string(2, '\0') + text).title);
    EXPECT_EQ("Hi", read_id3(4, 0, id3_frame("TIT2", text, 7, 2)).title);
}

TEST(Id3Tags, SkipAnExtendedHeader)
{
    EXPECT_EQ("A", read_id3(3, '\x40', big_endian(6, 8) + std::string(6, '\0') + id3_frame("TIT2", ZERO + "A", 8)).title);
    EXPECT_EQ("A", read_id3(4, '\x40', big_endian(6, 7) + std::string(2, '\0') + id3_frame("TIT2", ZERO + "A", 7)).title);
}

TEST(Id3Tags, CutOffHaveNothing)
{
    const std::string frame = id3_frame("TIT2", ZERO + "Something", 8);
    EXPECT_EQ("", read_id3(3, 0, frame.substr(0, frame.size() - 1)).title);
    EXPECT_EQ("", read_id3(3, 0, "TIT").title);
    EXPECT_EQ("", read_id3(3, '\x40', std::string("\xFF\xFF\xFF\xFF", 4)).title);
}

TEST(Id3Tags, AreReadFromTheEndOfOldFiles)
{
    std::string tag = "TAG" + std::string(125, '\0');
    tag.replace(3, 5, "Title");
    tag.replace(33, 30, std::string("Artist") + std::string(24, ' '));
    SongTags tags;
    ReadId3v1((const unsigned char *)tag.data(), tag.size(), tags);
    EXPECT_EQ("Title", tags.title);
    EXPECT_EQ("Artist", tags.artist);
    EXPECT_EQ("", tags.album);
}

TEST(Mp3Frames, SayTheirBitrate)
{
    static const unsigned char full_rate[] = {0xFF, 0xFB, 0x90, 0x00};
    static const unsigned char low_rate[] = {0xFF, 0xF3, 0x80, 0x00};
    EXPECT_EQ(128u, Mp3Bitrate(full_rate));
    EXPECT_EQ(64u, Mp3Bitrate(low_rate));
}

TEST(FlacTags, AreReadWhateverTheirCase)
{
    SongTags tags;
    ReadVorbisComment("Title=Caf\xC3\xA9", tags);
    ReadVorbisComment("ALBUM=a=b", tags);
    ReadVorbisComment("nothing", tags);
    EXPECT_EQ("Caf\xE9", tags.title);
    EXPECT_EQ("a=b", tags.album);
}

class WmaFile : public testing::Test, private ByteSource
{
  protected:
    void SetUp() override
    {
        std::string length(104, '\0');
        Put(length, 64, 35000000, 8); // In units of 100 ns
        Put(length, 80, 500, 8);
        const std::string texts = std::string("\x04\0\x04\0\0\0\0\0\0\0", 10) + std::string("H\0i\0M\0e\0", 8);
        const std::string album = Pair("Year", "2001") + Pair("WM/AlbumTitle", "Ours");
        const std::string objects = Object("\xA1\xDC\xAB\x8C\x47\xA9\xCF\x11\x8E\xE4\x00\xC0\x0C\x20\x53\x65", length.substr(24)) +
                                    Object("\x33\x26\xB2\x75\x8E\x66\xCF\x11\xA6\xD9\x00\xAA\x00\x62\xCE\x6C", texts) +
                                    Object("\x40\xA4\xD0\xD2\x07\xE3\xD2\x11\x97\xF0\x00\xA0\xC9\x5E\xA8\x50", Number(2) + album);
        m_data = Object("\x30\x26\xB2\x75\x8E\x66\xCF\x11\xA6\xD9\x00\xAA\x00\x62\xCE\x6C", std::string(6, '\0') + objects);
    }
    WmaHeader Header()
    {
        return ReadWmaHeader(*this);
    }

    std::string m_data;

  private:
    static void Put(std::string &data, size_t offset, unsigned long long value, size_t size)
    {
        data.replace(offset, size, (const char *)&value, size);
    }
    static std::string Number(size_t value)
    {
        return std::string((const char *)&value, sizeof(unsigned short));
    }
    // With the zero after it
    static std::string Wide(const std::string &text)
    {
        std::string wide;
        for (size_t i = 0; i <= text.size(); i++)
        {
            wide += std::string(1, text.c_str()[i]) + '\0';
        }
        return Number(wide.size()) + wide;
    }
    static std::string Pair(const std::string &name, const std::string &value)
    {
        return Wide(name) + Number(0) + Wide(value);
    }
    static std::string Object(const char *guid, const std::string &content)
    {
        std::string object = std::string(guid, 16) + std::string(8, '\0') + content;
        Put(object, 16, object.size(), 8);
        return object;
    }
    unsigned long long Size() const override
    {
        return m_data.size();
    }
    bool Read(unsigned long long offset, void *data, size_t size) override
    {
        if (offset + size > m_data.size())
        {
            return false;
        }
        memcpy(data, m_data.data() + offset, size);
        return true;
    }
};

TEST_F(WmaFile, HasATitleAndAnArtist)
{
    EXPECT_EQ("Hi", Header().tags.title);
    EXPECT_EQ("Me", Header().tags.artist);
}

TEST_F(WmaFile, HasAnAlbumAmongTheOtherTexts)
{
    EXPECT_EQ("Ours", Header().tags.album);
}

TEST_F(WmaFile, IsAsLongAsItPlays)
{
    EXPECT_EQ(3000u, Header().milliseconds);
}

TEST_F(WmaFile, HasNothingWhenItsCutOff)
{
    m_data.resize(m_data.size() - 1);
    EXPECT_EQ("", Header().tags.title);
}

TEST_F(WmaFile, HasNothingWhenAnObjectIsTooLong)
{
    m_data[30 + 16 + 3] = '\x7F';
    EXPECT_EQ(0u, Header().milliseconds);
}
