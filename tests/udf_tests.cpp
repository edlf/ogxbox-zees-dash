#include "udf_volume.h"
#include <gtest/gtest.h>
#include <map>
#include <string.h>
#include <string>

static const unsigned int PARTITION_SECTOR = 1000; // Block 0 of the partition
static const unsigned int FILE_SET_BLOCK = 1;
static const unsigned int ROOT_BLOCK = 2;

static std::string number(unsigned long long value, int bytes)
{
    std::string text;
    for (int i = 0; i < bytes; i++)
    {
        text += (char)(value >> (8 * i));
    }
    return text;
}

static std::string long_address(unsigned int size, unsigned int block, unsigned int partition)
{
    return number(size, 4) + number(block, 4) + number(partition, 2) + std::string(6, '\0');
}

static std::string short_address(unsigned int size, unsigned int block)
{
    return number(size, 4) + number(block, 4);
}

static std::string with_tag(int tag, std::string descriptor)
{
    descriptor.replace(0, 16, number(tag, 2) + std::string(14, '\0'));
    descriptor[4] = (char)((tag & 0xFF) + (tag >> 8));
    return descriptor;
}

static std::string file_description(int type, int allocation, unsigned long long size, const std::string &extents)
{
    std::string file(176, '\0');
    file[27] = (char)type;
    file[34] = (char)allocation;
    file.replace(56, 8, number(size, 8));
    file.replace(84, 12, number(0x1000 | 60, 2) + number(2026, 2) + std::string("\x0C\x1D\x08\x1E\x05\0\0\0", 8));
    file.replace(172, 4, number(extents.size(), 4));
    return with_tag(261, file + extents);
}

static std::string name_entry(const std::string &name, int flags, unsigned int block, unsigned int partition)
{
    std::string entry(38, '\0');
    entry[18] = (char)flags;
    entry[19] = (char)name.size();
    entry.replace(20, 16, long_address(DISC_SECTOR_SIZE, block, partition));
    entry += name;
    entry.resize((entry.size() + 3) & ~(size_t)3);
    return with_tag(257, entry);
}

static std::string embedded_folder(const std::string &names)
{
    return file_description(4, 3, names.size(), names);
}

static std::string embedded_file(const std::string &contents)
{
    return file_description(5, 3, contents.size(), contents);
}

static std::string plain_map()
{
    return std::string("\x01\x06\x01\0\0\0", 6);
}

static std::string other_map(const std::string &name, const std::string &end)
{
    std::string map(64, '\0');
    map[0] = 2;
    map[1] = 64;
    map.replace(5, name.size(), name);
    map.replace(40, end.size(), end);
    return map;
}

class UdfDisc : public SectorReader
{
  public:
    // files: the partition the files are described in
    UdfDisc(const std::string &maps, int map_count, unsigned int files) : m_files(files), m_count(0)
    {
        Put(16, std::string("\0BEA01", 6));
        Put(17, std::string("\0NSR02", 6));
        PutAnchor(256);
        std::string partition(200, '\0');
        partition.replace(188, 4, number(PARTITION_SECTOR, 4));
        Put(300, with_tag(5, partition));
        std::string volume(440, '\0');
        volume.replace(212, 4, number(DISC_SECTOR_SIZE, 4));
        volume.replace(248, 16, long_address(DISC_SECTOR_SIZE, FILE_SET_BLOCK, files));
        volume.replace(264, 8, number(maps.size(), 4) + number(map_count, 4));
        Put(301, with_tag(6, volume + maps));
        std::string file_set(400, '\0');
        PutBlock(FILE_SET_BLOCK, with_tag(256, file_set + long_address(DISC_SECTOR_SIZE, ROOT_BLOCK, files)));
    }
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
        return m_count;
    }
    void SetSectorCount(unsigned int count)
    {
        m_count = count;
    }
    void Put(unsigned int sector, std::string data)
    {
        data.resize(DISC_SECTOR_SIZE);
        m_sectors[sector] = data;
    }
    void PutBlock(unsigned int block, const std::string &data)
    {
        Put(PARTITION_SECTOR + block, data);
    }
    void PutAnchor(unsigned int sector)
    {
        Put(sector, with_tag(2, std::string(16, '\0') + number(16 * DISC_SECTOR_SIZE, 4) + number(300, 4) + std::string(8, '\0')));
    }
    void Remove(unsigned int sector)
    {
        m_sectors.erase(sector);
    }
    // One file, "a.txt", in the root
    void PutRootWith(unsigned int file_block)
    {
        PutBlock(ROOT_BLOCK,
                 embedded_folder(name_entry("\x08"
                                            "a.txt",
                                            0,
                                            file_block,
                                            m_files)));
    }

  private:
    unsigned int m_files;
    unsigned int m_count;
    std::map<unsigned int, std::string> m_sectors;
};

static std::string read_file(UdfDisc &disc, const std::string &path)
{
    UdfVolume volume(disc);
    DiscItem item;
    std::vector<DiscRun> runs;
    if (!volume.Open() || !volume.Find(path, item) || !volume.FindRuns(item, runs))
    {
        return "can't be read";
    }
    std::string contents;
    for (size_t i = 0; i < runs.size(); i++)
    {
        std::string data((size_t)(runs[i].first_byte + runs[i].size + DISC_SECTOR_SIZE), '\0');
        for (unsigned int j = 0; !runs[i].is_empty && j * DISC_SECTOR_SIZE < runs[i].first_byte + runs[i].size; j++)
        {
            disc.ReadSector(runs[i].first_sector + j, (unsigned char *)&data[j * DISC_SECTOR_SIZE]);
        }
        contents += data.substr(runs[i].first_byte, (size_t)runs[i].size);
    }
    return contents;
}

static std::string block_of(char letter)
{
    return std::string(DISC_SECTOR_SIZE, letter);
}

TEST(UdfVolumes, NamesAreLatin1OrWide)
{
    UdfDisc disc(plain_map(), 1, 0);
    disc.PutBlock(ROOT_BLOCK,
                  embedded_folder(name_entry("", 8, ROOT_BLOCK, 0) +
                                  name_entry("\x08"
                                             "caf\xE9.txt",
                                             0,
                                             5,
                                             0) +
                                  name_entry("\x08gone.txt", 4, 6, 0) + name_entry(std::string("\x10\x65\xE5\0a\0/\0b", 9), 2, 7, 0)));
    disc.PutBlock(5, embedded_file("hello"));
    UdfVolume volume(disc);
    std::vector<DiscItem> items;
    ASSERT_TRUE(volume.Open());
    ASSERT_TRUE(volume.List("\\", items));
    ASSERT_EQ(2u, items.size());
    EXPECT_EQ("caf\xE9.txt", items[0].name);
    EXPECT_FALSE(items[0].is_folder);
    EXPECT_EQ("_a_b", items[1].name);
    EXPECT_TRUE(items[1].is_folder);
}

TEST(UdfVolumes, FilesHaveTheirSizeAndTime)
{
    UdfDisc disc(plain_map(), 1, 0);
    disc.PutRootWith(5);
    disc.PutBlock(5, embedded_file("hello"));
    UdfVolume volume(disc);
    DiscItem item;
    ASSERT_TRUE(volume.Open());
    ASSERT_TRUE(volume.Find("\\A.TXT", item));
    EXPECT_EQ(5u, item.size);
    EXPECT_EQ(2026, item.modified.year);
    EXPECT_EQ(12, item.modified.month);
    EXPECT_EQ(29, item.modified.day);
    EXPECT_EQ(60, item.modified.minutes_east);
    EXPECT_FALSE(volume.Find("\\b.txt", item));
}

TEST(UdfVolumes, TheNextDiscsFilesAreFound)
{
    UdfDisc disc(plain_map(), 1, 0);
    disc.PutRootWith(5);
    disc.PutBlock(5, embedded_file("hello"));
    UdfVolume volume(disc);
    DiscItem item;
    ASSERT_TRUE(volume.Open());
    ASSERT_TRUE(volume.Find("\\a.txt", item));
    disc.PutBlock(ROOT_BLOCK, embedded_folder(name_entry("\x08next.txt", 0, 5, 0)));
    ASSERT_TRUE(volume.Open());
    EXPECT_TRUE(volume.Find("\\next.txt", item));
    EXPECT_FALSE(volume.Find("\\a.txt", item));
}

TEST(UdfVolumes, SmallFilesAreInTheirDescription)
{
    UdfDisc disc(plain_map(), 1, 0);
    disc.PutRootWith(5);
    disc.PutBlock(5, embedded_file("hello"));
    EXPECT_EQ("hello", read_file(disc, "\\a.txt"));
}

TEST(UdfVolumes, FilesCanBeInPiecesWithGaps)
{
    static const unsigned int NOT_RECORDED = 2u << 30;
    static const unsigned int CONTINUES = 3u << 30;
    UdfDisc disc(plain_map(), 1, 0);
    const std::string first = short_address(DISC_SECTOR_SIZE, 20) + short_address(NOT_RECORDED | DISC_SECTOR_SIZE, 0) + short_address(CONTINUES | 100, 6);
    const std::string more = short_address(DISC_SECTOR_SIZE, 10) + short_address(DISC_SECTOR_SIZE, 11);
    disc.PutRootWith(5);
    disc.PutBlock(5, file_description(5, 0, 3 * DISC_SECTOR_SIZE + 7, first));
    disc.PutBlock(6, with_tag(258, std::string(20, '\0') + number(more.size(), 4) + more));
    disc.PutBlock(20, block_of('a'));
    disc.PutBlock(10, block_of('b'));
    disc.PutBlock(11, block_of('c'));
    EXPECT_EQ(block_of('a') + block_of('\0') + block_of('b') + "ccccccc", read_file(disc, "\\a.txt"));
}

TEST(UdfVolumes, NeighbouringExtentsBecomeOneRun)
{
    static const unsigned int LONGEST = 0x3FFFF800;
    UdfDisc disc(plain_map(), 1, 0);
    disc.PutRootWith(5);
    const std::string extents = short_address(LONGEST, 20) + short_address(LONGEST, 20 + LONGEST / DISC_SECTOR_SIZE);
    disc.PutBlock(5, file_description(5, 0, 2ull * LONGEST, extents));
    UdfVolume volume(disc);
    DiscItem item;
    std::vector<DiscRun> runs;
    ASSERT_TRUE(volume.Open());
    ASSERT_TRUE(volume.Find("\\a.txt", item));
    ASSERT_TRUE(volume.FindRuns(item, runs));
    ASSERT_EQ(1u, runs.size());
    EXPECT_EQ(PARTITION_SECTOR + 20, runs[0].first_sector);
    EXPECT_EQ(2ull * LONGEST, runs[0].size);
}

TEST(UdfVolumes, WornOutPacketsAreReadFromTheirReplacement)
{
    const std::string map = other_map("*UDF Sparable Partition", number(32, 2) + number(1, 1) + number(0, 1) + number(2048, 4) + number(500, 4));
    UdfDisc disc(map, 1, 0);
    std::string table(56, '\0');
    table.replace(17, 18, "*UDF Sparing Table");
    table.replace(48, 2, number(2, 2));
    disc.Put(500, table + number(32, 4) + number(600, 4) + number(0xFFFFFFFF, 4) + number(632, 4));
    disc.PutRootWith(5);
    disc.PutBlock(5, file_description(5, 0, 3 * DISC_SECTOR_SIZE, short_address(3 * DISC_SECTOR_SIZE, 31)));
    disc.PutBlock(31, block_of('a'));
    disc.PutBlock(32, block_of('x'));
    disc.PutBlock(33, block_of('x'));
    disc.Put(600, block_of('b'));
    disc.Put(601, block_of('c'));
    EXPECT_EQ(block_of('a') + block_of('b') + block_of('c'), read_file(disc, "\\a.txt"));
}

// Blocks 1 and 2 are where they were, and 3 is a file that was written again
static std::string virtual_blocks()
{
    return number(0, 4) + number(1, 4) + number(2, 4) + number(41, 4);
}

static UdfDisc once_written_disc(const std::string &table)
{
    UdfDisc disc(plain_map() + other_map("*UDF Virtual Partition", ""), 2, 1);
    disc.PutRootWith(3);
    disc.PutBlock(3, embedded_file("old"));
    disc.PutBlock(41, embedded_file("new"));
    disc.PutBlock(42, table);
    disc.SetSectorCount(PARTITION_SECTOR + 43);
    return disc;
}

TEST(UdfVolumes, DiscsWrittenOnceHaveATableAtTheirEnd)
{
    const std::string contents = std::string("\x98", 1) + std::string(151, '\0') + virtual_blocks();
    UdfDisc disc = once_written_disc(file_description(248, 3, contents.size(), contents));
    EXPECT_EQ("new", read_file(disc, "\\a.txt"));
}

TEST(UdfVolumes, OldTablesEndWithTheirName)
{
    const std::string name("*UDF Virtual Alloc Tbl");
    const std::string contents = virtual_blocks() + std::string(1, '\0') + name + std::string(35 - name.size(), '\0');
    UdfDisc disc = once_written_disc(file_description(0, 3, contents.size(), contents));
    EXPECT_EQ("new", read_file(disc, "\\a.txt"));
}

TEST(UdfVolumes, TheDriveMayCountMoreSectorsThanWereWritten)
{
    const std::string contents = std::string("\x98", 1) + std::string(151, '\0') + virtual_blocks();
    UdfDisc disc = once_written_disc(file_description(248, 3, contents.size(), contents));
    disc.SetSectorCount(disc.SectorCount() + 2);
    EXPECT_EQ("new", read_file(disc, "\\a.txt"));
}

TEST(UdfVolumes, DescriptionsCanBeInAFileOfTheirOwn)
{
    UdfDisc disc(plain_map() + other_map("*UDF Metadata Partition", number(70, 4) + number(71, 4)), 2, 1);
    std::string names = embedded_folder(name_entry("\x08"
                                                   "a.txt",
                                                   0,
                                                   3,
                                                   1));
    disc.PutBlock(71, file_description(250, 0, 4 * DISC_SECTOR_SIZE, short_address(2 * DISC_SECTOR_SIZE, 80) + short_address(2 * DISC_SECTOR_SIZE, 90)));
    disc.PutBlock(80 + FILE_SET_BLOCK, with_tag(256, std::string(400, '\0') + long_address(DISC_SECTOR_SIZE, ROOT_BLOCK, 1)));
    disc.PutBlock(90, names);
    disc.PutBlock(91, file_description(5, 1, 4, long_address(4, 50, 0)));
    disc.PutBlock(50, "data");
    EXPECT_EQ("data", read_file(disc, "\\a.txt"));
}

TEST(UdfVolumes, TheAnchorCanBeAtTheEnd)
{
    UdfDisc disc(plain_map(), 1, 0);
    disc.PutRootWith(5);
    disc.PutBlock(5, embedded_file("hello"));
    disc.Remove(256);
    disc.PutAnchor(1999);
    EXPECT_FALSE(UdfVolume(disc).Open());
    disc.SetSectorCount(2000);
    EXPECT_TRUE(UdfVolume(disc).Open());
}

TEST(UdfVolumes, OtherDiscsAreRefused)
{
    UdfDisc disc(plain_map(), 1, 0);
    disc.PutRootWith(5);
    disc.Put(17, std::string("\0TEA01", 6));
    EXPECT_FALSE(UdfVolume(disc).Open());
}

TEST(UdfVolumes, UnknownPartitionsAreRefused)
{
    UdfDisc disc(other_map("*Something else", ""), 1, 0);
    disc.PutRootWith(5);
    EXPECT_FALSE(UdfVolume(disc).Open());
}

TEST(UdfVolumes, DamagedMapsAreRefused)
{
    UdfDisc disc(plain_map(), 3, 0);
    disc.PutRootWith(5);
    EXPECT_FALSE(UdfVolume(disc).Open());
}

TEST(UdfVolumes, ExtentsThatGoInACircleAreRefused)
{
    const std::string circle = short_address((3u << 30) | 100, 6);
    UdfDisc disc(plain_map(), 1, 0);
    disc.PutRootWith(5);
    disc.PutBlock(5, file_description(5, 0, 100, circle));
    disc.PutBlock(6, with_tag(258, std::string(20, '\0') + number(circle.size(), 4) + circle));
    EXPECT_EQ("can't be read", read_file(disc, "\\a.txt"));
}

TEST(UdfVolumes, ExtentsAfterTheFilesEndArentRead)
{
    const std::string circle = short_address(5, 7) + short_address((3u << 30) | 100, 6);
    UdfDisc disc(plain_map(), 1, 0);
    disc.PutRootWith(5);
    disc.PutBlock(5, file_description(5, 0, 10, circle));
    disc.PutBlock(6, with_tag(258, std::string(20, '\0') + number(circle.size(), 4) + circle));
    disc.PutBlock(7, "hello");
    EXPECT_EQ("hellohello", read_file(disc, "\\a.txt"));
}

TEST(UdfVolumes, DescriptionsLongerThanTheirBlockAreRefused)
{
    UdfDisc disc(plain_map(), 1, 0);
    std::string file = embedded_file("hello");
    file.replace(172, 4, number(3000, 4));
    disc.PutRootWith(5);
    disc.PutBlock(5, file);
    EXPECT_EQ("can't be read", read_file(disc, "\\a.txt"));
}

TEST(UdfVolumes, AFileWithADamagedDescriptionStillShows)
{
    UdfDisc disc(plain_map(), 1, 0);
    disc.PutRootWith(5);
    UdfVolume volume(disc);
    std::vector<DiscItem> items;
    ASSERT_TRUE(volume.Open());
    ASSERT_TRUE(volume.List("\\", items));
    EXPECT_EQ(1u, items.size());
}
