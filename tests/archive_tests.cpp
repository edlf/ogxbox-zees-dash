#include "archive.h"
#include "miniz.h"
#include "rar_filters.h"
#include "rar_input.h"
#include "rar_parts.h"
#include "rar_window.h"
#include "zip_writer.h"
#include <gtest/gtest.h>
#include <string.h>

static const size_t PLENTY = 64 * 1024 * 1024;

class TextSource : public ByteSource
{
  public:
    explicit TextSource(const std::string &data) : m_data(data)
    {
    }
    unsigned long long Size() const
    {
        return m_data.size();
    }
    bool Read(unsigned long long offset, void *data, size_t size)
    {
        if (offset + size > m_data.size())
        {
            return false;
        }
        memcpy(data, m_data.data() + offset, size);
        return true;
    }

  private:
    std::string m_data;
};

class TextParts : public ArchiveParts
{
  public:
    TextParts &Add(const std::string &data)
    {
        m_parts.push_back(TextSource(data));
        return *this;
    }
    ByteSource *Part(size_t index)
    {
        return (index < m_parts.size()) ? &m_parts[index] : NULL;
    }

  private:
    std::vector<TextSource> m_parts;
};

class TextSink : public RewindableSink
{
  public:
    TextSink() : passed(0)
    {
    }
    bool Write(const void *data, size_t size)
    {
        text.append(static_cast<const char *>(data), size);
        return true;
    }
    bool Pass(size_t size)
    {
        passed += size;
        return true;
    }
    bool GoBackTo(unsigned long long offset)
    {
        text.erase((size_t)offset);
        return true;
    }

    std::string text;
    size_t passed;
};

static std::string number(unsigned long long value, int bytes)
{
    std::string text;
    for (int i = 0; i < bytes; i++)
    {
        text += (char)(value >> (8 * i));
    }
    return text;
}

static unsigned int crc_of(const std::string &data)
{
    return (unsigned int)mz_crc32(MZ_CRC32_INIT, (const unsigned char *)data.data(), data.size());
}

// One entry's bytes, or the error
static std::string extract(ArchiveParts &parts, size_t index)
{
    std::string error;
    Archive *archive = OpenArchive(parts, PLENTY, error);
    if (archive == NULL)
    {
        return error;
    }
    TextSink sink;
    const bool extracted = archive->Extract(index, sink);
    error = archive->Error();
    delete archive;
    return extracted ? sink.text : error;
}

// What rar packs: bits, the high ones first
class RarBits
{
  public:
    RarBits() : m_free(0)
    {
    }
    RarBits &Bits(const char *bits)
    {
        for (; *bits != '\0'; bits++)
        {
            if (m_free == 0)
            {
                m_bytes += '\0';
                m_free = 8;
            }
            m_free--;
            m_bytes[m_bytes.size() - 1] |= (*bits - '0') << m_free;
        }
        return *this;
    }
    RarBits &Number(unsigned int value, int count)
    {
        std::string bits;
        for (int i = count - 1; i >= 0; i--)
        {
            bits += (value >> i & 1) ? '1' : '0';
        }
        return Bits(bits.c_str());
    }
    const std::string &Bytes() const
    {
        return m_bytes;
    }
    int FreeBits() const
    {
        return m_free;
    }

  private:
    std::string m_bytes;
    int m_free;
};

// Rar 5

static std::string rar5_header(const std::string &fields)
{
    const std::string sized = number(fields.size(), 1) + fields;
    return number(crc_of(sized), 4) + sized;
}

enum Rar5Flags
{
    CONTINUES = 0x08,
    GOES_ON = 0x10
};

struct Rar5File
{
    std::string name;
    std::string data;
    int flags;
    int packing;
    unsigned int size;
    unsigned int crc;
};

static std::string rar5_file(const Rar5File &file)
{
    std::string fields = number(2, 1) + number(0x02 | file.flags, 1) + number(file.data.size(), 1);
    fields += number(0x04, 1) + number(file.size, 1) + number(0, 1) + number(file.crc, 4);
    fields += number(0x80 | (file.packing & 0x7F), 1) + number(file.packing >> 7, 1) + number(0, 1);
    return rar5_header(fields + number(file.name.size(), 1) + file.name) + file.data;
}

static std::string rar5_start(int part)
{
    const std::string signature("Rar!\x1A\x07\x01\0", 8);
    return signature + rar5_header(number(1, 1) + number(0, 1) + number(part > 0 ? 3 : 0, 1) + (part > 0 ? number(part, 1) : ""));
}

static std::string rar5_end(bool has_next)
{
    return rar5_header(number(5, 1) + number(0, 1) + number(has_next ? 1 : 0, 1));
}

// "abc" and a match for the rest of "abcabcabc"
static std::string rar5_packed()
{
    RarBits bits;
    for (int code = 0; code < 20; code++)
    {
        bits.Number((code == 1 || code == 2 || code == 18 || code == 19) ? 2 : 0, 4);
    }
    // Code lengths: 1 is 00, 2 is 01, 11 and more zeros are 11
    bits.Bits("11").Number(97 - 11, 7).Bits("010101");
    bits.Bits("11").Number(138 - 11, 7).Bits("11").Number(28 - 11, 7).Bits("01");
    bits.Bits("11").Number(41 - 11, 7).Bits("00").Bits("11").Number(121 - 11, 7);
    bits.Bits("00").Bits("01").Bits("10").Bits("11").Bits("0");

    const unsigned char flags = (unsigned char)(0xC0 | (7 - bits.FreeBits()));
    const unsigned char size = (unsigned char)bits.Bytes().size();
    return number(flags, 1) + number(0x5A ^ flags ^ size, 1) + number(size, 1) + bits.Bytes();
}

TEST(Rar5, StoredFilesInParts)
{
    const unsigned int crc = crc_of("Hello world");
    const Rar5File first = {"docs/hi.txt", "Hello", GOES_ON, 0, 11, 0};
    const Rar5File second = {"docs/hi.txt", " world", CONTINUES, 0, 11, crc};
    TextParts parts;
    parts.Add(rar5_start(0) + rar5_file(first) + rar5_end(true)).Add(rar5_start(1) + rar5_file(second) + rar5_end(false));
    EXPECT_EQ("Hello world", extract(parts, 0));
}

TEST(Rar5, Matches)
{
    const Rar5File file = {"a", rar5_packed(), 0, 3 << 7, 9, crc_of("abcabcabc")};
    TextParts parts;
    parts.Add(rar5_start(0) + rar5_file(file) + rar5_end(false));
    EXPECT_EQ("abcabcabc", extract(parts, 0));
}

TEST(Rar5, WrongChecksum)
{
    const Rar5File file = {"a", rar5_packed(), 0, 3 << 7, 9, 1};
    TextParts parts;
    parts.Add(rar5_start(0) + rar5_file(file) + rar5_end(false));
    EXPECT_EQ("It's damaged.", extract(parts, 0));
}

TEST(Rar5, OnlyFromTheFirstPart)
{
    TextParts parts;
    parts.Add(rar5_start(1) + rar5_end(false));
    EXPECT_EQ("Open its first part instead.", extract(parts, 0));
}

TEST(Rar5, MissingPart)
{
    const Rar5File first = {"a", "Hello", GOES_ON, 0, 11, 0};
    TextParts parts;
    parts.Add(rar5_start(0) + rar5_file(first) + rar5_end(true));
    EXPECT_EQ("One of its parts is missing.", extract(parts, 0));
}

// Rar 3 and 4

static std::string rar3_header(int type, int flags, const std::string &fields)
{
    const std::string rest = number(type, 1) + number(flags, 2) + number(7 + fields.size(), 2) + fields;
    return number(crc_of(rest) & 0xFFFF, 2) + rest;
}

struct Rar3File
{
    std::string name;
    std::string data;
    int flags;
    int method;
    unsigned int size;
    unsigned int crc;
};

static std::string rar3_file(const Rar3File &file)
{
    const unsigned int noon_2004 = (24u << 25) | (2 << 21) | (29 << 16) | (12 << 11);
    std::string fields = number(file.data.size(), 4) + number(file.size, 4) + number(0, 1) + number(file.crc, 4) + number(noon_2004, 4);
    fields += number(29, 1) + number(file.method, 1) + number(file.name.size(), 2) + number(0x20, 4) + file.name;
    return rar3_header(0x74, 0x8000 | file.flags, fields) + file.data;
}

static std::string rar3_start()
{
    return std::string("Rar!\x1A\x07\0", 7) + rar3_header(0x73, 0, std::string(6, '\0'));
}

static std::string rar3_packed()
{
    RarBits bits;
    bits.Bits("00");
    for (int code = 0; code < 20; code++)
    {
        bits.Number((code >= 1 && code <= 3) ? 2 : (code >= 18) ? 3 : 0, 4);
    }
    // Code lengths: 1 is 00, 2 is 01, 3 is 10, 11 and more zeros are 111
    bits.Bits("111").Number(97 - 11, 7).Bits("010101");
    bits.Bits("111").Number(138 - 11, 7).Bits("111").Number(18 - 11, 7).Bits("10");
    bits.Bits("111").Number(17 - 11, 7).Bits("10");
    bits.Bits("111").Number(26 - 11, 7).Bits("00").Bits("111").Number(102 - 11, 7);
    bits.Bits("00").Bits("01").Bits("10").Bits("111").Bits("0").Bits("110").Bits("01");
    return bits.Bytes();
}

TEST(Rar3, StoredFilesInParts)
{
    const Rar3File first = {"hi.txt", "Hello", 0x02, 0x30, 11, 0};
    const Rar3File second = {"hi.txt", " world", 0x01, 0x30, 11, crc_of("Hello world")};
    TextParts parts;
    parts.Add(rar3_start() + rar3_file(first)).Add(rar3_start() + rar3_file(second));
    EXPECT_EQ("Hello world", extract(parts, 0));
}

TEST(Rar3, Matches)
{
    const Rar3File file = {"a", rar3_packed(), 0, 0x33, 9, crc_of("abcabcabc")};
    TextParts parts;
    parts.Add(rar3_start() + rar3_file(file));
    EXPECT_EQ("abcabcabc", extract(parts, 0));
}

TEST(Rar3, SolidFilesGoOnFromTheOnesBefore)
{
    const Rar3File first = {"a", rar3_packed(), 0, 0x33, 9, crc_of("abcabcabc")};
    const Rar3File second = {"b", rar3_packed(), 0x10, 0x33, 9, crc_of("abcabcabc")};
    TextParts parts;
    parts.Add(rar3_start() + rar3_file(first) + rar3_file(second));
    std::string error;
    Archive *archive = OpenArchive(parts, PLENTY, error);
    ASSERT_TRUE(archive != NULL);
    TextSink sink;
    EXPECT_TRUE(archive->Extract(1, sink));
    EXPECT_EQ("abcabcabc", sink.text);
    EXPECT_EQ(9u, sink.passed);
    delete archive;
}

// The second of two solid files, after unpacking the first was tried
static std::string extract_after(const Rar3File &first)
{
    const Rar3File second = {"b", rar3_packed(), 0x10, 0x33, 9, crc_of("abcabcabc")};
    TextParts parts;
    parts.Add(rar3_start() + rar3_file(first) + rar3_file(second));
    std::string error;
    Archive *archive = OpenArchive(parts, PLENTY, error);
    if (archive == NULL)
    {
        return error;
    }
    TextSink unused;
    EXPECT_FALSE(archive->Extract(0, unused));
    TextSink sink;
    const bool extracted = archive->Extract(1, sink);
    error = archive->Error();
    delete archive;
    return extracted ? sink.text : error;
}

TEST(Rar3, SolidFileAfterOneWithAWrongChecksum)
{
    const Rar3File first = {"a", rar3_packed(), 0, 0x33, 9, 1};
    EXPECT_EQ("abcabcabc", extract_after(first));
}

TEST(Rar3, SolidFileAfterOneThatCantBeUnpacked)
{
    const Rar3File first = {"a", rar3_packed().substr(0, 4), 0, 0x33, 9, crc_of("abcabcabc")};
    EXPECT_EQ("It needs a file before it that couldn't be unpacked.", extract_after(first));
}

TEST(Rar3, NamesWithCharactersOutsideTheOldOnes)
{
    // "Ete" with accents: the plain name, then each character's low byte
    const std::string name = std::string("?t?.txt") + '\0' + '\0' + '\0' + "\xC9t\xE9." + '\0' + "txt";
    const Rar3File file = {name, "", 0x200, 0x30, 0, 0};
    TextParts parts;
    parts.Add(rar3_start() + rar3_file(file));
    std::string error;
    Archive *archive = OpenArchive(parts, PLENTY, error);
    ASSERT_TRUE(archive != NULL);
    EXPECT_EQ("\xC9t\xE9.txt", archive->Entries()[0].path);
    delete archive;
}

TEST(Rar3, NamesOutsideLatin1AreCodes)
{
    // Two whole characters, then the rest of the plain name
    const std::string name = std::string("??.txt") + '\0' + '\0' + '\xAC' + "\xE5\x65\x2C\x67" + '\x02';
    const Rar3File file = {name, "", 0x200, 0x30, 0, 0};
    TextParts parts;
    parts.Add(rar3_start() + rar3_file(file));
    std::string error;
    Archive *archive = OpenArchive(parts, PLENTY, error);
    ASSERT_TRUE(archive != NULL);
    EXPECT_EQ("<65E5672C>.txt", archive->Entries()[0].path);
    delete archive;
}

TEST(Rar3, Password)
{
    const Rar3File file = {"a", "x", 0x04, 0x33, 1, 0};
    TextParts parts;
    parts.Add(rar3_start() + rar3_file(file));
    EXPECT_EQ("It has a password.", extract(parts, 0));
}

TEST(Rar3, TooOld)
{
    std::string data = rar3_start() + std::string();
    std::string fields = number(1, 4) + number(1, 4) + number(0, 1) + number(0, 4) + number(0, 4) + number(20, 1) + number(0x33, 1);
    data += rar3_header(0x74, 0x8000, fields + number(1, 2) + number(0x20, 4) + "a") + "x";
    TextParts parts;
    parts.Add(data);
    EXPECT_EQ("It was packed with a WinRAR older than version 3.", extract(parts, 0));
}

// The filters no rar at hand uses

TEST(RarFilters, ArmCalls)
{
    const unsigned char packed[] = {0x10, 0, 0, 0xEB, 0x10, 0, 0, 0xEB, 0x10, 0, 0, 0xEA};
    const unsigned char expected[] = {0x0F, 0, 0, 0xEB, 0x0E, 0, 0, 0xEB, 0x10, 0, 0, 0xEA};
    std::vector<unsigned char> block(packed, packed + sizeof(packed));
    const RarFilter filter = {RAR_FILTER_ARM_CALLS, 0, sizeof(packed), 0, 0, 0};
    UndoRarFilter(filter, 4, block);
    EXPECT_EQ(std::vector<unsigned char>(expected, expected + sizeof(expected)), block);
}

TEST(RarFilters, ItaniumCalls)
{
    // A bundle whose last slot is a call: its target is at bits 100 to 119, its
    // kind at 124 to 127
    std::vector<unsigned char> block(48);
    block[0] = 0x10;
    block[15] = 0x50;
    block[12] = 0x50; // 5
    const RarFilter filter = {RAR_FILTER_ITANIUM_CALLS, 0, 48, 0, 0, 0};
    UndoRarFilter(filter, 32, block);
    EXPECT_EQ(0x30, block[12]);
    EXPECT_EQ(0x50, block[15]);
}

class IgnoringSink : public ByteSink
{
  public:
    bool Write(const void *, size_t) override
    {
        return true;
    }
};

// Two filters, the second from start on, both 1000 bytes
static bool ends_with_filters(uint32_t start)
{
    IgnoringSink sink;
    RarWindow window;
    EXPECT_TRUE(window.Allocate(0x20000));
    window.BeginFile(sink, 3000);
    const RarFilter first = {RAR_FILTER_X86_CALLS, 0, 1000, 0, 0, 0};
    const RarFilter second = {RAR_FILTER_X86_CALLS, start, 1000, 0, 0, 0};
    window.AddFilter(first);
    window.AddFilter(second);
    for (int i = 0; i < 3000; i++)
    {
        window.Put(0);
    }
    return window.EndFile();
}

TEST(RarFilters, FollowEachOther)
{
    EXPECT_TRUE(ends_with_filters(0));
    EXPECT_TRUE(ends_with_filters(1000));
}

TEST(RarFilters, CantOverlap)
{
    EXPECT_FALSE(ends_with_filters(999));
}

TEST(RarParts, Names)
{
    EXPECT_EQ("Game.part1.rar", RarPartName("Game.part1.rar", 0));
    EXPECT_EQ("Game.part2.rar", RarPartName("Game.part1.rar", 1));
    EXPECT_EQ("Game.part010.rar", RarPartName("Game.part001.rar", 9));
    EXPECT_EQ("Game.r00", RarPartName("Game.rar", 1));
    EXPECT_EQ("Game.s00", RarPartName("Game.rar", 101));
    EXPECT_EQ("GAME.R01", RarPartName("GAME.RAR", 2));
}

// Zips

static std::string make_zip()
{
    TextSink sink;
    ZipWriter writer(sink);
    const unsigned int time = ToDosTime(2004, 2, 29, 12, 0, 0);
    EXPECT_TRUE(writer.AddFolder("caf\xE9", time));
    EXPECT_TRUE(writer.BeginFile("caf\xE9\\menu.txt", time));
    EXPECT_TRUE(writer.WriteFile("tea ", 4) && writer.WriteFile("tea tea", 7) && writer.EndFile());
    EXPECT_TRUE(writer.Finish());
    return sink.text;
}

TEST(Zip, ReadsWhatItWrites)
{
    TextParts parts;
    parts.Add(make_zip());
    EXPECT_EQ("tea tea tea", extract(parts, 1));
}

TEST(Zip, ListsWhatItWrites)
{
    TextParts parts;
    parts.Add(make_zip());
    std::string error;
    Archive *archive = OpenArchive(parts, PLENTY, error);
    ASSERT_TRUE(archive != NULL);
    const std::vector<ArchiveEntry> entries = archive->Entries();
    delete archive;
    ASSERT_EQ(2u, entries.size());
    EXPECT_EQ("caf\xE9", entries[0].path);
    EXPECT_TRUE(entries[0].is_folder);
    EXPECT_EQ("caf\xE9\\menu.txt", entries[1].path);
    EXPECT_EQ(11u, entries[1].size);
    EXPECT_EQ(1078056000u, entries[1].modified.seconds);
}

TEST(Zip, DroppedFileLeavesNoTrace)
{
    TextSink with_dropped;
    TextSink without;
    ZipWriter dropping(with_dropped);
    ZipWriter plain(without);
    EXPECT_TRUE(dropping.BeginFile("half", 0) && dropping.WriteFile(std::string(200000, 'x').data(), 200000) && dropping.DropFile());
    EXPECT_TRUE(dropping.BeginFile("whole", 0) && dropping.WriteFile("tea", 3) && dropping.EndFile() && dropping.Finish());
    EXPECT_TRUE(plain.BeginFile("whole", 0) && plain.WriteFile("tea", 3) && plain.EndFile() && plain.Finish());
    EXPECT_EQ(without.text, with_dropped.text);
}

TEST(Zip, IsEmptyAfterDroppingItsOnlyFile)
{
    TextSink sink;
    ZipWriter writer(sink);
    EXPECT_TRUE(writer.BeginFile("half", 0) && writer.DropFile());
    EXPECT_TRUE(writer.IsEmpty());
}

TEST(Zip, RefusesOtherFiles)
{
    TextParts parts;
    parts.Add("Just some text, longer than a zip's smallest size of 22 bytes");
    EXPECT_EQ("It isn't a zip, or it's damaged.", extract(parts, 0));
}

TEST(Archives, PathsStayInTheirFolder)
{
    EXPECT_EQ("Windows\\x", CleanArchivePath("..\\..\\Windows\\x"));
    EXPECT_EQ("C_\\x", CleanArchivePath("C:\\x"));
    EXPECT_EQ("a\\b", CleanArchivePath("/a/./b/"));
}

TEST(Archives, FoldersInOtherCaseAreTheSame)
{
    const ArchiveTime no_time = {0, false};
    const ArchiveEntry files[] = {{"Games\\a", false, 1, no_time}, {"GAMES\\b", false, 2, no_time}};
    EXPECT_EQ(1u, ListArchiveFolder(std::vector<ArchiveEntry>(files, files + 2), "").size());
}

TEST(Archives, FoldersThatOnlyShowInPaths)
{
    const ArchiveTime no_time = {0, false};
    const ArchiveEntry files[] = {{"Games\\Halo\\a", false, 1, no_time}, {"Games\\b", false, 2, no_time}, {"Gamesaves\\c", false, 3, no_time}};
    const std::vector<ArchiveEntry> entries(files, files + 3);
    const std::vector<ArchiveEntry> top = ListArchiveFolder(entries, "");
    ASSERT_EQ(2u, top.size());
    EXPECT_EQ("Games", top[0].path);
    EXPECT_TRUE(top[0].is_folder);
    const std::vector<ArchiveEntry> games = ListArchiveFolder(entries, "Games");
    ASSERT_EQ(2u, games.size());
    EXPECT_EQ("Halo", games[0].path);
    EXPECT_EQ("b", games[1].path);
    EXPECT_EQ(2u, games[1].size);
}
