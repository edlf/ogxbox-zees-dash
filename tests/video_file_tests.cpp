#include "video_builder.h"
#include "video_file.h"
#include <gtest/gtest.h>

class VideoFile : public testing::Test
{
  protected:
    void SetUp() override
    {
        m_video.AddPacket("Kp");
        m_video.AddPacket("pppp");
        m_video.Finish();
    }
    bool Read()
    {
        return m_index.Read(m_video);
    }

    VideoBuilder m_video;
    VideoIndex m_index;
};

TEST_F(VideoFile, IsWholeWithAllItsPackets)
{
    EXPECT_TRUE(Read());
    EXPECT_EQ(2u, m_index.Packets().size());
}

TEST_F(VideoFile, IsNotWholeWhenItsCutOffInAPacket)
{
    m_video.data.resize(m_video.data.size() - 1);
    EXPECT_FALSE(Read());
}

TEST_F(VideoFile, IsNotWholeWhenAPacketIsMissing)
{
    Read();
    m_video.data.resize((size_t)m_index.Packets()[1].offset);
    EXPECT_FALSE(Read());
}

TEST_F(VideoFile, IsNotWholeWithAPacketLargerThanItSays)
{
    m_video.data.replace(8, 4, std::string("\x10\0\0\0", 4));
    EXPECT_FALSE(Read());
}

TEST_F(VideoFile, IsNotWholeWhenEmpty)
{
    m_video.data.clear();
    EXPECT_FALSE(Read());
}

TEST_F(VideoFile, IsNotWholeWithoutTheMagic)
{
    m_video.data[12] = 'X';
    EXPECT_FALSE(Read());
}

TEST_F(VideoFile, SaysHowLongItIs)
{
    Read();
    EXPECT_EQ(VideoBuilder::MILLISECONDS + 0u, m_index.Milliseconds());
}

TEST_F(VideoFile, SharesTheTimeBetweenThePicturesWithoutSound)
{
    Read();
    EXPECT_EQ(VideoBuilder::MILLISECONDS / 3, m_index.Packets()[1].start);
}

TEST_F(VideoFile, TakesTheTimeOfThePacketsWithSound)
{
    VideoBuilder video(1);
    video.AddPacket("Kp", 200, "0123");
    video.AddPacket("pp", 300, "4567");
    video.Finish();
    EXPECT_TRUE(m_index.Read(video));
    EXPECT_EQ(200u, m_index.Packets()[1].start);
}

TEST_F(VideoFile, FindsThePacketOfATime)
{
    Read();
    EXPECT_EQ(0u, m_index.PacketAt(20499));
    EXPECT_EQ(1u, m_index.PacketAt(20500));
    EXPECT_EQ(1u, m_index.PacketAt(1000000));
}
