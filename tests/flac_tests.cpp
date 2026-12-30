#include "dr_libs.h"
#include "flac_encoder.h"
#include "md5.h"
#include <gtest/gtest.h>
#include <math.h>
#include <string.h>

static std::string to_hex(const std::string &bytes)
{
    static const char digits[] = "0123456789abcdef";
    std::string text;
    for (size_t i = 0; i < bytes.size(); i++)
    {
        text += digits[(unsigned char)bytes[i] >> 4];
        text += digits[bytes[i] & 15];
    }
    return text;
}

static std::string md5_of(const std::string &text)
{
    Md5 md5;
    md5.Add(text.data(), text.size());
    return to_hex(md5.Digest());
}

// From RFC 1321

TEST(Md5Sum, OfNothing)
{
    EXPECT_EQ("d41d8cd98f00b204e9800998ecf8427e", md5_of(""));
}

TEST(Md5Sum, OfLessThanABlock)
{
    EXPECT_EQ("f96b697d7cb7938d525a2f31aaf161d0", md5_of("message digest"));
}

TEST(Md5Sum, OfMoreThanABlock)
{
    EXPECT_EQ("57edf4a22be3c955ac49da2e2107b67a", md5_of("12345678901234567890123456789012345678901234567890123456789012345678901234567890"));
}

TEST(Bits, StartWithTheHighest)
{
    BitWriter bits;
    bits.Put(5, 3);
    bits.PutZeros(40);
    bits.Put(1, 1);
    bits.Align();
    EXPECT_EQ("a00000000010", to_hex(bits.Bytes()));
}

class Flac : public testing::Test, private ByteSink
{
  protected:
    typedef std::vector<int16_t> Samples;

    void Encode(const Samples &samples, size_t samples_at_a_time = 1000)
    {
        FlacEncoder encoder(*this, m_tags);
        m_header_size = encoder.Header().size();
        for (size_t at = 0; at < samples.size(); at += samples_at_a_time)
        {
            const size_t count = std::min(samples_at_a_time, samples.size() - at);
            ASSERT_TRUE(encoder.Write(&samples[at], count / FLAC_CHANNELS));
        }
        ASSERT_TRUE(encoder.Finish());
        m_header = encoder.Header();
    }
    // With the frames' checksums looked at
    Samples Decode()
    {
        const std::string file = m_header + m_frames;
        Samples samples;
        drflac *flac = drflac_open_memory(file.data(), file.size(), NULL);
        EXPECT_TRUE(flac != NULL);
        if (flac != NULL)
        {
            samples.resize((size_t)flac->totalPCMFrameCount * FLAC_CHANNELS + FLAC_CHANNELS);
            samples.resize((size_t)drflac_read_pcm_frames_s16(flac, flac->totalPCMFrameCount + 1, samples.data()) * FLAC_CHANNELS);
            drflac_close(flac);
        }
        return samples;
    }
    static Samples Music(size_t count)
    {
        Samples samples;
        for (size_t i = 0; i < count; i++)
        {
            samples.push_back((int16_t)(9000 * sin(i * 0.03) + 5000 * sin(i * 0.171) + (int)(i * 7919 % 61)));
            samples.push_back((int16_t)(8000 * sin(i * 0.03) - 6000 * sin(i * 0.05)));
        }
        return samples;
    }
    static Samples Noise(size_t count)
    {
        Samples samples;
        unsigned int random = 1;
        for (size_t i = 0; i < FLAC_CHANNELS * count; i++)
        {
            random = random * 1103515245 + 12345;
            samples.push_back((int16_t)(random >> 16));
        }
        return samples;
    }

    std::vector<std::string> m_tags;
    std::string m_header;
    std::string m_frames;
    size_t m_header_size = 0;

  private:
    bool Write(const void *data, size_t size) override
    {
        m_frames.append((const char *)data, size);
        return true;
    }
};

TEST_F(Flac, GivesTheSameMusicBack)
{
    const Samples samples = Music(50000);
    Encode(samples);
    EXPECT_EQ(samples, Decode());
}

TEST_F(Flac, MakesMusicSmaller)
{
    Encode(Music(50000));
    EXPECT_LT(m_frames.size(), 50000u * 4 * 7 / 10);
}

TEST_F(Flac, GivesNoiseBack)
{
    const Samples samples = Noise(10000);
    Encode(samples);
    EXPECT_EQ(samples, Decode());
}

TEST_F(Flac, HardlyMakesNoiseLarger)
{
    Encode(Noise(40960));
    EXPECT_LT(m_frames.size(), 40960u * 4 + 10 * 20);
}

TEST_F(Flac, WritesSilenceInAFewBytes)
{
    const Samples samples(FLAC_CHANNELS * 40960, 0);
    Encode(samples);
    EXPECT_EQ(samples, Decode());
    EXPECT_LT(m_frames.size(), 200u);
}

TEST_F(Flac, KeepsTheLoudestSteps)
{
    Samples samples;
    for (size_t i = 0; i < 9000; i++)
    {
        samples.push_back((i / 3) % 2 ? 32767 : -32768);
        samples.push_back((i / 3) % 2 ? -32768 : 32767);
    }
    Encode(samples);
    EXPECT_EQ(samples, Decode());
}

TEST_F(Flac, KeepsEveryLengthOfTheLastFrame)
{
    for (size_t extra = 1; extra < 40; extra++)
    {
        m_frames.clear();
        const Samples samples = Music(4096 + extra);
        Encode(samples);
        ASSERT_EQ(samples, Decode()) << extra;
    }
}

TEST_F(Flac, KeepsManyFrames)
{
    const Samples samples(FLAC_CHANNELS * 4096 * 2100, 7);
    Encode(samples, 100000);
    EXPECT_EQ(samples, Decode());
}

TEST_F(Flac, HasTheSumOfItsSamples)
{
    static const size_t SUM_OFFSET = 26;
    const Samples samples = Music(5000);
    Encode(samples);
    EXPECT_EQ(md5_of(std::string((const char *)samples.data(), samples.size() * sizeof(samples[0]))), to_hex(m_header.substr(SUM_OFFSET, 16)));
}

TEST_F(Flac, KeepsItsHeaderAsLongAsAtTheStart)
{
    m_tags.push_back("TITLE=Track 1");
    Encode(Music(5000));
    EXPECT_EQ(m_header_size, m_header.size());
}

static void collect_tags(void *tags, drflac_metadata *metadata)
{
    if (metadata->type != DRFLAC_METADATA_BLOCK_TYPE_VORBIS_COMMENT)
    {
        return;
    }
    drflac_vorbis_comment_iterator next;
    drflac_uint32 length;
    const char *tag;
    drflac_init_vorbis_comment_iterator(&next, metadata->data.vorbis_comment.commentCount, metadata->data.vorbis_comment.pComments);
    while ((tag = drflac_next_vorbis_comment(&next, &length)) != NULL)
    {
        ((std::vector<std::string> *)tags)->push_back(std::string(tag, length));
    }
}

TEST_F(Flac, HasTheTags)
{
    m_tags.push_back("TITLE=Track 1");
    m_tags.push_back("ARTIST=Somebody");
    Encode(Music(100));
    const std::string file = m_header + m_frames;
    std::vector<std::string> tags;
    drflac *flac = drflac_open_memory_with_metadata(file.data(), file.size(), collect_tags, &tags, NULL);
    ASSERT_TRUE(flac != NULL);
    drflac_close(flac);
    EXPECT_EQ(m_tags, tags);
}
