#include "cd_tracks.h"
#include "iso_volume.h"
#include <gtest/gtest.h>
#include <map>
#include <string.h>
#include <string>

// A table of contents: control, track number, minute, second and frame of each
class TocBuilder
{
  public:
    TocBuilder() : m_bytes(4, 0)
    {
    }
    TocBuilder &Add(int control, int number, int minute, int second, int frame)
    {
        const unsigned char entry[] = {
            0, (unsigned char)control, (unsigned char)number, 0, 0, (unsigned char)minute, (unsigned char)second, (unsigned char)frame};
        m_bytes.insert(m_bytes.end(), entry, entry + sizeof(entry));
        m_bytes[1] = (unsigned char)(m_bytes.size() - 2);
        return *this;
    }
    std::vector<CdTrack> Parse()
    {
        m_bytes.resize(804);
        return ParseCdTracks(&m_bytes[0], m_bytes.size());
    }

  private:
    std::vector<unsigned char> m_bytes;
};

TEST(CdTracks, EndWhereTheNextStarts)
{
    const std::vector<CdTrack> tracks = TocBuilder().Add(0x10, 1, 0, 2, 0).Add(0x10, 2, 3, 2, 0).Add(0x10, 0xAA, 5, 2, 30).Parse();
    ASSERT_EQ(2u, tracks.size());
    EXPECT_EQ(1, tracks[0].number);
    EXPECT_EQ(0u, tracks[0].first_sector);
    EXPECT_EQ(180000u, CdTrackMilliseconds(tracks[0]));
    EXPECT_EQ(13500u, tracks[1].first_sector);
    EXPECT_EQ(120400u, CdTrackMilliseconds(tracks[1]));
}

TEST(CdTracks, TakeTheirSectorsOfSound)
{
    const CdTrack longest = {1, 0, 360000};

    EXPECT_EQ(846720000ull, CdTrackBytes(longest));
}

TEST(CdTracks, DataTracksAreLeftOut)
{
    const std::vector<CdTrack> first = TocBuilder().Add(0x14, 1, 0, 2, 0).Add(0x10, 2, 10, 2, 0).Add(0x10, 0xAA, 12, 2, 0).Parse();
    ASSERT_EQ(1u, first.size());
    EXPECT_EQ(2, first[0].number);

    // An enhanced CD's data is in a second session
    const std::vector<CdTrack> last = TocBuilder().Add(0x10, 1, 0, 2, 0).Add(0x14, 2, 10, 2, 0).Add(0x14, 0xAA, 12, 2, 0).Parse();
    ASSERT_EQ(1u, last.size());
    EXPECT_EQ(45000u - 11400u, last[0].sector_count);
}

TEST(CdTracks, ADataDiscOrNoAnswerHasNone)
{
    EXPECT_TRUE(TocBuilder().Add(0x14, 1, 0, 2, 0).Add(0x14, 0xAA, 12, 2, 0).Parse().empty());
    const unsigned char nothing[] = {0};
    EXPECT_TRUE(ParseCdTracks(nothing, 0).empty());
}

// A small disc, sector by sector
class FakeDisc : public SectorReader
{
  public:
    bool ReadSector(unsigned int sector, unsigned char *data)
    {
        if (m_sectors.count(sector) == 0)
        {
            return false;
        }
        memcpy(data, m_sectors[sector].data(), DISC_SECTOR_SIZE);
        return true;
    }
    unsigned int SectorCount()
    {
        return 0;
    }
    void AddDescriptor(unsigned int sector, int type, const char *escapes, unsigned int root)
    {
        std::string data(DISC_SECTOR_SIZE, '\0');
        data[0] = (char)type;
        data.replace(1, 5, "CD001");
        data.replace(88, strlen(escapes), escapes);
        const std::string record = Record(std::string(1, '\0'), 2, root, DISC_SECTOR_SIZE);
        data.replace(156, record.size(), record);
        m_sectors[sector] = data;
    }
    void AddFolder(unsigned int sector, const std::string &records)
    {
        m_sectors[sector] = (records + std::string(DISC_SECTOR_SIZE, '\0')).substr(0, DISC_SECTOR_SIZE);
    }
    static std::string Record(const std::string &name, int flags, unsigned int sector, unsigned int size)
    {
        std::string record(33, '\0');
        PutNumber(record, 2, sector);
        PutNumber(record, 10, size);
        const char time[] = {106, 12, 28, 13, 5, 9, 4};
        record.replace(18, sizeof(time), time, sizeof(time));
        record[25] = (char)flags;
        record[32] = (char)name.size();
        record += name;
        record.resize((record.size() + 1) & ~(size_t)1);
        record[0] = (char)record.size();
        return record;
    }
    static std::string Dots(unsigned int sector)
    {
        return Record(std::string(1, '\0'), 2, sector, DISC_SECTOR_SIZE) + Record("\x01", 2, sector, DISC_SECTOR_SIZE);
    }
    static std::string Wide(const std::string &name)
    {
        std::string wide;
        for (size_t i = 0; i < name.size(); i++)
        {
            wide += std::string(1, '\0') + name[i];
        }
        return wide;
    }

  private:
    static void PutNumber(std::string &record, size_t at, unsigned int number)
    {
        for (int i = 0; i < 4; i++)
        {
            record[at + i] = (char)(number >> (8 * i));
        }
    }
    std::map<unsigned int, std::string> m_sectors;
};

TEST(IsoVolumes, PlainNamesLoseTheirVersion)
{
    FakeDisc disc;
    disc.AddDescriptor(16, 1, "", 20);
    disc.AddDescriptor(17, 255, "", 0);
    disc.AddFolder(20, FakeDisc::Dots(20) + FakeDisc::Record("README.TXT;1", 0, 30, 1234) + FakeDisc::Record("LICENSE.;1", 0, 31, 5));
    IsoVolume volume(disc);
    std::vector<DiscItem> items;
    ASSERT_TRUE(volume.Open());
    ASSERT_TRUE(volume.List("\\", items));
    ASSERT_EQ(2u, items.size());
    EXPECT_EQ("README.TXT", items[0].name);
    EXPECT_EQ(1234u, items[0].size);
    EXPECT_EQ(30u, items[0].block);
    EXPECT_EQ(2006, items[0].modified.year);
    EXPECT_EQ(60, items[0].modified.minutes_east);
    EXPECT_EQ("LICENSE", items[1].name);
}

TEST(IsoVolumes, FoldersOnlyHaveWhatIsInThem)
{
    FakeDisc disc;
    disc.AddDescriptor(16, 1, "", 20);
    disc.AddDescriptor(17, 255, "", 0);
    disc.AddFolder(20, FakeDisc::Dots(20) + FakeDisc::Record("A", 2, 21, DISC_SECTOR_SIZE) + FakeDisc::Record("ROOT.TXT;1", 0, 30, 5));
    disc.AddFolder(21, FakeDisc::Dots(21) + FakeDisc::Record("INSIDE.TXT;1", 0, 31, 5));
    IsoVolume volume(disc);
    std::vector<DiscItem> items;
    ASSERT_TRUE(volume.Open());
    ASSERT_TRUE(volume.List("\\", items));
    ASSERT_TRUE(volume.List("\\A", items));
    ASSERT_EQ(1u, items.size());
    EXPECT_EQ("INSIDE.TXT", items[0].name);
}

TEST(IsoVolumes, NamesCanBePartsOfAPath)
{
    FakeDisc disc;
    disc.AddDescriptor(16, 1, "", 20);
    disc.AddFolder(20, FakeDisc::Dots(20) + FakeDisc::Record("", 2, 20, DISC_SECTOR_SIZE) + FakeDisc::Record("A\\B", 0, 21, 5));
    IsoVolume volume(disc);
    std::vector<DiscItem> items;
    ASSERT_TRUE(volume.Open());
    ASSERT_TRUE(volume.List("\\", items));
    ASSERT_EQ(1u, items.size());
    EXPECT_EQ("A_B", items[0].name);
}

TEST(IsoVolumes, LongNamesAreUsedIfThereAreAny)
{
    FakeDisc disc;
    disc.AddDescriptor(16, 1, "", 20);
    disc.AddDescriptor(17, 2, "%/E", 21);
    disc.AddFolder(20, FakeDisc::Dots(20));
    disc.AddFolder(21, FakeDisc::Dots(21) + FakeDisc::Record(FakeDisc::Wide("My Music"), 2, 22, DISC_SECTOR_SIZE));
    disc.AddFolder(22, FakeDisc::Dots(22) + FakeDisc::Record(std::string("\x30\x42", 2) + FakeDisc::Wide(" a song.wma"), 0, 40, 9));
    IsoVolume volume(disc);
    DiscItem item;
    ASSERT_TRUE(volume.Open());
    ASSERT_TRUE(volume.Find("\\my music\\_ A SONG.wma", item));
    EXPECT_EQ("_ a song.wma", item.name);
    EXPECT_FALSE(item.is_folder);
    EXPECT_FALSE(volume.Find("\\my music\\other", item));
    EXPECT_FALSE(volume.Find("\\my music\\_ a song.wma\\x", item));
}

TEST(IsoVolumes, TheNextDiscCanBeOfAnotherKind)
{
    FakeDisc disc;
    disc.AddDescriptor(16, 2, "%/E", 21);
    IsoVolume volume(disc);
    ASSERT_TRUE(volume.Open());

    disc.AddDescriptor(16, 1, "", 20);
    disc.AddDescriptor(17, 255, "", 0);
    disc.AddFolder(20, FakeDisc::Record("NEW.TXT;1", 0, 30, 5));
    DiscItem item;
    ASSERT_TRUE(volume.Open());
    EXPECT_TRUE(volume.Find("\\new.txt", item));
}

TEST(IsoVolumes, FilesInPartsAreOne)
{
    FakeDisc disc;
    disc.AddDescriptor(16, 1, "", 20);
    disc.AddFolder(20, FakeDisc::Record("BIG.BIN;1", 128, 30, 0xFFFFF800) + FakeDisc::Record("BIG.BIN;1", 0, 30 + 0x1FFFFF, 4096));
    IsoVolume volume(disc);
    std::vector<DiscItem> items;
    ASSERT_TRUE(volume.Open());
    ASSERT_TRUE(volume.List("\\", items));
    ASSERT_EQ(1u, items.size());
    EXPECT_EQ(0x100000800ull, items[0].size);
}

TEST(IsoVolumes, OtherAndDamagedDiscsAreRefused)
{
    FakeDisc empty;
    EXPECT_FALSE(IsoVolume(empty).Open());

    FakeDisc damaged;
    std::string cut = FakeDisc::Record("NAME.TXT;1", 0, 30, 5);
    cut[32] = (char)200; // A name longer than its record
    damaged.AddDescriptor(16, 1, "", 20);
    damaged.AddFolder(20, cut);
    IsoVolume volume(damaged);
    std::vector<DiscItem> items;
    ASSERT_TRUE(volume.Open());
    EXPECT_TRUE(volume.List("\\", items));
    EXPECT_TRUE(items.empty());
}
