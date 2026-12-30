#include "video_builder.h"
#include "video_seek.h"
#include <gtest/gtest.h>

// 400 ms in each packet: keys at 0, 200 and 900
class VideoSeek : public testing::Test
{
  protected:
    VideoSeek() : m_video(1), m_seeker(m_video, m_index)
    {
    }
    void SetUp() override
    {
        m_video.AddPacket("KpKq", 400, std::string(200, 'a') + std::string(200, 'b'));
        m_video.AddPacket("pppp", 400, std::string(400, 'c'));
        m_video.AddPacket("pKpr", 400, std::string(100, 'd') + std::string(300, 'e'));
        m_video.Finish();
        m_index.Read(m_video);
    }
    // The packet it starts with
    VideoPacketData Started()
    {
        return VideoPacketData(m_start.first_packet);
    }
    VideoFileHeader Header()
    {
        VideoFileHeader header;
        memcpy(&header, m_start.first_packet.data(), sizeof(header));
        return header;
    }

    VideoBuilder m_video;
    VideoIndex m_index;
    VideoSeeker m_seeker;
    VideoStart m_start;
};

TEST_F(VideoSeek, GoesForwardToTheNextKey)
{
    EXPECT_TRUE(m_seeker.FindAfter(300, m_start));
    EXPECT_EQ(900u, m_start.milliseconds);
    EXPECT_EQ(3u, m_start.next_packet);
}

TEST_F(VideoSeek, GoesBackToTheKeyBefore)
{
    EXPECT_TRUE(m_seeker.FindBefore(850, m_start));
    EXPECT_EQ(200u, m_start.milliseconds);
    EXPECT_EQ(1u, m_start.next_packet);
}

TEST_F(VideoSeek, GoesBackToTheStart)
{
    EXPECT_TRUE(m_seeker.FindBefore(0, m_start));
    EXPECT_EQ(0u, m_start.milliseconds);
}

TEST_F(VideoSeek, FindsNothingAfterTheLastKey)
{
    EXPECT_FALSE(m_seeker.FindAfter(901, m_start));
}

TEST_F(VideoSeek, LeavesOutPacketsWithWrongSizes)
{
    // The pictures of the third would take 4 MB
    m_video.data[(size_t)m_index.Packets()[2].offset + 6] |= 0x40;
    EXPECT_FALSE(m_seeker.FindAfter(300, m_start));
}

TEST_F(VideoSeek, StartsWithTheKeyAndWhatFollows)
{
    m_seeker.FindAfter(900, m_start);
    const std::vector<VideoFrame> frames = Started().Frames();
    ASSERT_EQ(3u, frames.size());
    EXPECT_TRUE(frames[0].is_key);
    EXPECT_EQ(200u, frames[2].time);
}

TEST_F(VideoSeek, StartsWithTheSoundOfTheKey)
{
    m_seeker.FindAfter(900, m_start);
    EXPECT_EQ(std::string::npos, m_start.first_packet.find("dd"));
    EXPECT_NE(std::string::npos, m_start.first_packet.find(std::string(300, 'e')));
}

TEST_F(VideoSeek, KeepsTheSettingsOfThePictures)
{
    m_seeker.FindAfter(900, m_start);
    EXPECT_NE(std::string::npos, m_start.first_packet.find("\x78\x56\x34\x12"));
}

TEST_F(VideoSeek, MakesAWholeFirstPacket)
{
    m_seeker.FindBefore(300, m_start);
    EXPECT_EQ(m_start.first_packet.size(), Header().packet_size);
    EXPECT_EQ(m_index.Packets()[1].size, Header().next_packet_size);
}
