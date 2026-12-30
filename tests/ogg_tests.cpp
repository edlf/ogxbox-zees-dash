#include "ogg_reader.h"
#include "song_tags.h"
#include <gtest/gtest.h>
#include <string.h>

static const unsigned char CONTINUED = 1;
static const unsigned char LAST = 4;

template <typename Number> static std::string bytes_of(Number number)
{
    return std::string((const char *)&number, sizeof(number));
}

class OggFile : public testing::Test, private ByteSource
{
  protected:
    OggFile() : m_reader(*this), m_page_number(0)
    {
    }
    // segments are the sizes in the header
    void AddPage(const std::string &segments, const std::string &content, unsigned char flags = 0, unsigned int stream = 7)
    {
        m_data += std::string("OggS\0", 5) + (char)flags + bytes_of(m_end_position) + bytes_of(stream) + bytes_of(m_page_number++) + bytes_of(0) +
                  (char)segments.size() + segments + content;
    }
    void AddPacket(const std::string &packet, unsigned int stream = 7)
    {
        AddPage(std::string(1, (char)packet.size()), packet, 0, stream);
    }
    std::string Next()
    {
        std::string packet;
        return m_reader.NextPacket(packet) ? packet : "(end)";
    }

    OggReader m_reader;
    std::string m_data;
    unsigned int m_page_number;
    unsigned long long m_end_position = 0;

  private:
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

TEST_F(OggFile, HasThePacketsOfAPage)
{
    AddPage("\x02\x03", "abcde");
    EXPECT_EQ("ab", Next());
    EXPECT_EQ("cde", Next());
    EXPECT_EQ("(end)", Next());
}

TEST_F(OggFile, HasPacketsOverSeveralPages)
{
    AddPage("\xFF", std::string(255, 'a'));
    AddPage("\x01\x01", "bc", CONTINUED);
    EXPECT_EQ(std::string(255, 'a') + "b", Next());
    EXPECT_EQ("c", Next());
}

TEST_F(OggFile, HasPacketsThatEndWithAFullSegment)
{
    AddPage(std::string("\xFF\0\x01", 3), std::string(255, 'a') + "b");
    EXPECT_EQ(std::string(255, 'a'), Next());
    EXPECT_EQ("b", Next());
}

TEST_F(OggFile, FindsThePlaceBeforeASample)
{
    // 100 samples a page, larger than what is searched in steps
    for (int i = 0; i < 40; i++)
    {
        m_end_position = i * 100;
        AddPage(std::string(20, (char)0xFE), std::string(20 * 254, 'a'));
    }
    Next();
    const OggPlace place = m_reader.FindPlace(2550);
    const size_t page_size = m_data.size() / 40;
    EXPECT_EQ(place.position * page_size / 100, place.page);
    EXPECT_EQ(place.page + page_size, place.next_page);
    EXPECT_EQ(2500u, place.position);
}

TEST_F(OggFile, FindsAPlaceInAShortFile)
{
    AddPacket("one");
    m_end_position = 100;
    AddPacket("two");
    m_end_position = 200;
    AddPacket("three");
    Next();
    EXPECT_EQ(100u, m_reader.FindPlace(150).position);
}

TEST_F(OggFile, GoesToAPage)
{
    AddPacket("one");
    const size_t second = m_data.size();
    AddPacket("two");
    Next();
    Next();
    m_reader.GoTo(second);
    EXPECT_EQ("two", Next());
}

TEST_F(OggFile, LeavesOutAPacketWithALostPage)
{
    AddPage("\xFF", std::string(255, 'a'));
    m_page_number++;
    AddPage("\x01\x01", "bc", CONTINUED);
    EXPECT_EQ("c", Next());
}

TEST_F(OggFile, LeavesOutTheOtherStreams)
{
    AddPacket("mine");
    AddPacket("other", 8);
    AddPacket("too");
    EXPECT_EQ("mine", Next());
    EXPECT_EQ("too", Next());
}

TEST_F(OggFile, GoesOnAfterDamage)
{
    AddPacket("one");
    m_data += "OggS, not a page, and more of that until the next";
    AddPacket("two");
    EXPECT_EQ("one", Next());
    EXPECT_EQ("two", Next());
}

TEST_F(OggFile, StopsAfterTheLastPage)
{
    AddPage("\x01", "a", LAST);
    AddPacket("another song");
    EXPECT_EQ("a", Next());
    EXPECT_EQ("(end)", Next());
}

TEST_F(OggFile, EndsWhenItsCutOff)
{
    AddPacket("one");
    AddPage("\x01\x01", "tw");
    m_data.resize(m_data.size() - 1);
    EXPECT_EQ("one", Next());
    EXPECT_EQ("(end)", Next());
    EXPECT_EQ("(end)", Next());
}

TEST_F(OggFile, KnowsWhereItEnds)
{
    m_end_position = 48000;
    AddPacket("one");
    m_end_position = ~0ull; // No packet ends there
    AddPacket("two");
    AddPacket("other", 8);
    Next();
    EXPECT_EQ(48000u, m_reader.EndPosition());
}

TEST(OpusHeaders, SayHowToDecode)
{
    const std::string packet("OpusHead\x01\x02\x38\x01\x80\xBB\0\0\0\xFF\0", 19);
    const OpusHeader header = ReadOpusHeader(packet);
    EXPECT_EQ(2u, header.channels);
    EXPECT_EQ(312u, header.skipped_samples);
    EXPECT_EQ(-256, header.gain);
}

TEST(OpusHeaders, OfOthersHaveNoChannels)
{
    EXPECT_EQ(0u, ReadOpusHeader("\x01vorbis, but it's as long as one").channels);
    EXPECT_EQ(0u, ReadOpusHeader("OpusHead").channels);
}

static std::string read_title(const std::string &packet)
{
    SongTags tags;
    ReadOggTags(packet, tags);
    return tags.title;
}

static const std::string ONE_TAG = bytes_of(3) + "Zee" + bytes_of(1) + bytes_of(8) + "TITLE=Hi";

TEST(OggTags, AreReadInBothKinds)
{
    EXPECT_EQ("Hi", read_title("OpusTags" + ONE_TAG));
    EXPECT_EQ("Hi", read_title("\x03vorbis" + ONE_TAG));
}

TEST(OggTags, CutOffHaveNothing)
{
    EXPECT_EQ("", read_title("OpusTags" + ONE_TAG.substr(0, ONE_TAG.size() - 1)));
    EXPECT_EQ("", read_title("OpusTags\xFF\xFF\xFF\xFF"));
}
